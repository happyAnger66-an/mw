#include <iostream>
#include <memory>
#include <strstream>

#include <ros/datatypes.h>
#include <ros/serialized_message.h>
#include <ros/subscription_callback_helper.h>
#include "shm_sub/shm_subscriber.h"

namespace shm_sub {

using shm_transport::TsStatus;

static constexpr int kShmOpenRetryIntervalInS = 1;

ShmSubscriber::ShmSubscriber(const std::string& topic_name)
    : topic_name_(topic_name), started_(false) {}

ShmSubscriber::~ShmSubscriber() {
  if (started_) {
    ShutDown();
  }
}

void ShmSubscriber::Start() {
  if (started_) {
    return;
  }
  started_ = true;
  LOG(INFO) << "Shm subsribe [ " << topic_name_ << " ] start ";
  sub_thread_ = std::thread([this]() { this->threadFunc(); });
}

void ShmSubscriber::ShutDown() {
  if (!started_) {
    return;
  }

  started_ = false;
  sub_thread_.join();

  if (shm_ts_) {
    shm_ts_->Close();
  }

  LOG(INFO) << "Shm subscriber " << topic_name_.c_str() << " exit!";
}

bool ShmSubscriber::addCallback(
    const std::string& topic, const ros::SubscriptionCallbackHelperPtr& helper,
    const std::string& md5sum, ros::CallbackQueueInterface* queue,
    int32_t queue_size, bool allow_concurrent_callbacks) {
  CallbackInfoPtr info(boost::make_shared<CallbackInfo>());
  info->helper_ = helper;
  info->callback_queue_ = queue;
  info->subscription_queue_ = boost::make_shared<ros::SubscriptionQueue>(
      topic, queue_size, allow_concurrent_callbacks);

  {
    std::lock_guard<std::mutex> lck(callbacks_mutex_);
    callbacks_.push_back(info);
  }

  return true;
}

uint32_t ShmSubscriber::handleMessage(
    uint8_t* data, uint32_t data_len, bool ser, bool nocopy,
    const boost::shared_ptr<ros::package::M_string>& connection_header) {
  // Cache the deserializers by type info.  If all the subscriptions are the
  // same type this has the same performance as before.  If there are
  // subscriptions with different C++ type (but same ROS message type), this now
  // works correctly rather than passing garbage to the messages with different
  // C++ types than the first one.
  // cached_deserializers_.clear();

  uint8_t* p = new uint8_t[data_len];
  memcpy(p, data, data_len);
  ros::SerializedMessage m(boost::shared_array<uint8_t>(p), data_len);

  ros::Time receipt_time = ros::Time::now();
  std::lock_guard<std::mutex> lck(callbacks_mutex_);
  for (V_CallbackInfo::iterator cb = callbacks_.begin(); cb != callbacks_.end();
       ++cb) {
    bool was_full = false;
    const CallbackInfoPtr& info = *cb;

    ros::MessageDeserializerPtr deserializer;
    deserializer = boost::make_shared<ros::MessageDeserializer>(
        info->helper_, m, connection_header);
    info->subscription_queue_->push(
        info->helper_, deserializer, info->has_tracked_object_,
        info->tracked_object_, nocopy, receipt_time, &was_full);
    if (!was_full) {
      info->callback_queue_->addCallback(info->subscription_queue_,
                                         (uint64_t)info.get());
    }
  }

  return 0;
}

void ShmSubscriber::threadFunc() {
  pthread_setname_np(pthread_self(), topic_name_.c_str());
  shm_ts_ = std::make_unique<shm_transport::ShmTransport>(
      topic_name_, shm_transport::OpenFlag::READ);

  TsStatus open_status = TsStatus::UNKOWN;
  int open_times = 0;
  while (open_status != TsStatus::READY && ros::ok() && started_) {
    open_status = shm_ts_->Open();
    if (open_status == TsStatus::READY) {
      LOG(INFO) << "Shm subscribe topic: " << topic_name_ << " success. !!!";
      break;
    }

    if (open_times == 0) {
      LOG(INFO) << "Shm subscriber topic: " << topic_name_
                << " no publisher. !!!";
    }

    open_times++;
    sleep(kShmOpenRetryIntervalInS);
  }

  ros::M_stringPtr header_ptr(new ros::M_string());
  (*header_ptr)["topic"] = topic_name_;
  (*header_ptr)["md5sum"] = shm_ts_->get_md5sum();
  (*header_ptr)["type"] = shm_ts_->get_datatype();
  (*header_ptr)["message_definition"] = shm_ts_->get_msg_def();
  ros::VoidConstPtr msg;

  /* This function is called in shm memory item lock, so must as quickly as
   * possible.*/
  auto read_msg = ([&](uint8_t* data, uint32_t data_len) -> int32_t {
    handleMessage(data, data_len, true, false, header_ptr);
    return 0;
  });

  int read_failed_cnts = 0;
  while (started_ && ros::ok()) {
    if (read_failed_cnts > 10) {
      read_failed_cnts = 0;
      shm_ts_->Close();
      open_times = 0;
      open_status = TsStatus::UNKOWN;
      while (open_status != TsStatus::READY && ros::ok() && started_) {
        open_status = shm_ts_->Open();
        if (open_status == TsStatus::READY) {
          LOG(INFO) << "Shm subscribe topic: " << topic_name_
                    << " success. !!!";
          break;
        }
        if (open_times == 0) {
          LOG(INFO) << "Shm subscriber topic: " << topic_name_
                    << " no publisher. !!!";
        }
        open_times++;
        sleep(kShmOpenRetryIntervalInS);
      }
    }

    int read_ret = shm_ts_->Read(read_msg);
    if (read_ret <= 0) {
      if (read_failed_cnts == 10) {
        LOG(INFO) << "Shm subscriber topic: " << topic_name_
                  << " read no message. !!!";
      }
      read_failed_cnts++;
      continue;
    }

    read_failed_cnts = 0;
  }
}

}  // namespace shm_sub

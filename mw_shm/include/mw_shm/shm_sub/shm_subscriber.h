#pragma once

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <boost/enable_shared_from_this.hpp>
#include <boost/interprocess/sync/interprocess_mutex.hpp>
#include <boost/interprocess/sync/scoped_lock.hpp>
#include <boost/make_shared.hpp>
#include <boost/thread/mutex.hpp>
#include <boost/thread/recursive_mutex.hpp>

#include <algorithm>
#include <thread>
#include <ros/callback_queue.h>
#include <ros/forwards.h>

#include <ros/init.h>
#include <ros/package.h>
#include <ros/subscription_queue.h>
#include <ros/transport_hints.h>

#include "ros/header.h"
#include "ros/message_deserializer.h"
#include "ros/message_event.h"
#include "ros/names.h"
#include "ros/parameter_adapter.h"
#include "ros/ros.h"
#include "ros/subscribe_options.h"
#include "ros/subscription.h"
#include "ros/subscription_callback_helper.h"
#include "ros/this_node.h"
#include "ros/topic_manager.h"
#include "mw_shm/shm_transport/shm_transport.h"

namespace shm_sub {

class ShmSubscriber {
 public:
  explicit ShmSubscriber(const std::string& topic_name);
  ~ShmSubscriber();

  template <class M>
  void subscribe(
      ros::NodeHandle* node_handle, const std::string& topic,
      uint32_t queue_size,
      const boost::function<void(const boost::shared_ptr<M const>&)>& callback,
      const ros::VoidConstPtr& tracked_object = ros::VoidConstPtr(),
      const ros::TransportHints& transport_hints = ros::TransportHints()) {
    ros::SubscribeOptions ops;
    ops.template init<M>(topic, queue_size, callback);
    ops.tracked_object = tracked_object;
    ops.transport_hints = transport_hints;
    ops.callback_queue = node_handle->getCallbackQueue();
    return subscribe(ops);
  }

  template <class M, class C>
  void subscribe(
      ros::NodeHandle* node_handle, const std::string& topic,
      uint32_t queue_size, const boost::function<void(C)>& callback,
      const ros::VoidConstPtr& tracked_object = ros::VoidConstPtr(),
      const ros::TransportHints& transport_hints = ros::TransportHints()) {
    ros::SubscribeOptions ops;
    ops.template initByFullCallbackType<C>(topic, queue_size, callback);
    ops.tracked_object = tracked_object;
    ops.transport_hints = transport_hints;
    ops.callback_queue = node_handle->getCallbackQueue();
    return subscribe(ops);
  }

  void subscribe(ros::SubscribeOptions ops) {
    if (ops.callback_queue == nullptr) {
      ops.callback_queue = ros::getGlobalCallbackQueue();
    }
    addCallback(ops.topic, ops.helper, ops.md5sum, ops.callback_queue,
                ops.queue_size);
  }

  void Start();
  void ShutDown();

  std::string getTopic() const { return topic_name_; }
  inline bool IsStarted() { return started_; }

  int64_t pop_receipt_time() {
    int64_t receipt_time = -1;
    {
      std::lock_guard<std::mutex> lck(receipt_lock_);
      if (receipt_times_.size() > 0) {
        receipt_time = receipt_times_.front();
        receipt_times_.pop_front();
      }
    }

    return receipt_time;
  }

 private:
  std::string topic_name_;
  uint32_t queue_size_;
  std::string md5sum_;
  std::string datatype_;

  struct CallbackInfo {
    ros::CallbackQueueInterface* callback_queue_;

    // Only used if callback_queue_ is non-NULL (NodeHandle API)
    ros::SubscriptionCallbackHelperPtr helper_;
    ros::SubscriptionQueuePtr subscription_queue_;
    bool has_tracked_object_;
    ros::VoidConstWPtr tracked_object_;
  };
  typedef boost::shared_ptr<CallbackInfo> CallbackInfoPtr;
  typedef std::vector<CallbackInfoPtr> V_CallbackInfo;
  //  ros::SubscriptionCallbackHelperPtr helper_;
  V_CallbackInfo callbacks_;
  std::mutex callbacks_mutex_;

  std::thread sub_thread_;
  std::unique_ptr<shm_transport::ShmTransport> shm_ts_;

  std::deque<int64_t> receipt_times_;
  std::mutex receipt_lock_;

 private:
  void add_receipt_time(int64_t time) {
    std::lock_guard<std::mutex> lck(receipt_lock_);
    receipt_times_.push_back(time);
  }

  bool addCallback(const std::string& topic,
                   const ros::SubscriptionCallbackHelperPtr& helper,
                   const std::string& md5sum,
                   ros::CallbackQueueInterface* queue, int32_t queue_size,
                   bool allow_concurrent_callbacks = false);
  uint32_t handleMessage(
      uint8_t* data, uint32_t data_len, bool ser, bool nocopy,
      const boost::shared_ptr<ros::package::M_string>& connection_header);

  void threadFunc();
  bool started_;
};  // namespace ros_util

}  // namespace shm_sub
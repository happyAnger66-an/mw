#include "mw_shm/shm_stats/shm_hz.h"

#include <cmath>
#include <algorithm>
#include <numeric>
#include <sstream>
#include <glog/logging.h>
#include <boost/numeric/conversion/cast.hpp>

namespace shm_stats {

static constexpr int kMinWindowSize = 5;
static constexpr int kMaxTimeGap = 5;

int32_t ShmHz::open_for_read() {
  std::string shm_name(name_);
  replace(shm_name.begin(), shm_name.end(), '/', ':');

  try {
    shm_mgr_ = new boost::interprocess::managed_shared_memory(
        boost::interprocess::open_only, shm_name.c_str());
  } catch (boost::interprocess::interprocess_exception& e) {
    LOG(WARNING) << "Open shm: " << name_.c_str()
                 << " read only failed !!! reason: " << e.what();
    return -1;
  }

  std::stringstream ss;
  ss << shm_name << "_queue";
  queue_ = shm_mgr_->find<ShmQueue>(ss.str().c_str()).first;

  if (!queue_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Open shm queue: " << name_.c_str()
                 << "read only failed !!!";
    return -1;
  }

  ss << "_mutex";
  mutex_ =
      shm_mgr_->find<boost::interprocess::interprocess_mutex>(ss.str().c_str())
          .first;
  if (!mutex_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Open shm queue mutex: " << name_.c_str()
                 << "read only failed !!!";
    return -1;
  }

  ss.clear();
  ss << shm_name << "_shm_time";
  shm_time_ = shm_mgr_->find<ShmTime>(ss.str().c_str()).first;
  if (!shm_time_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Open shm queue time: " << name_.c_str()
                 << "read only failed !!!";
    return -1;
  }
  window_size_ = shm_time_->window_size_;

  return 0;
}

int32_t ShmHz::open_for_write() {
  fini();

  std::string shm_name(name_);
  replace(shm_name.begin(), shm_name.end(), '/', ':');

  try {
    shm_mgr_ = new boost::interprocess::managed_shared_memory(
        boost::interprocess::create_only, shm_name.c_str(), shm_size_);
  } catch (boost::interprocess::interprocess_exception& e) {
    LOG(WARNING) << "Create shm " << name_.c_str()
                 << " only failed !!! reason: " << e.what();
    return -1;
  }

  std::stringstream ss;
  ss << shm_name << "_queue";
  const ShmDoubleAllocator alloc_inst(shm_mgr_->get_segment_manager());
  queue_ = shm_mgr_->construct<ShmQueue>(ss.str().c_str())(alloc_inst);

  if (!queue_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Create shm queue result failed: " << shm_name;
    return -1;
  }

  ss << "_mutex";
  mutex_ = shm_mgr_->construct<boost::interprocess::interprocess_mutex>(
      ss.str().c_str())();
  if (!mutex_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Create shm queue mutex result failed: " << shm_name;
    return -1;
  }

  ss.clear();
  ss << shm_name << "_shm_time";
  shm_time_ = shm_mgr_->construct<ShmTime>(ss.str().c_str())();
  if (!shm_time_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Create shm queue time result failed: " << shm_name;
    return -1;
  }

  shm_time_->time_first_ = -1;
  shm_time_->time_last_ = -1;
  shm_time_->window_size_ = window_size_;
  return 0;
}

int32_t ShmHz::Open() {
  if (flag_ == ShmFlag::READ) {
    return open_for_read();
  } else if (flag_ == ShmFlag::WRITE) {
    return open_for_write();
  } else {
    LOG(WARNING) << "ShmHz Unkown open flag " << static_cast<int>(flag_);
  }

  return -1;
}

void ShmHz::AddSample(double cur_time) {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(*mutex_);

  if (cur_time == 0) {
    queue_->clear();
    return;
  }

  double time_gap = 0.0;
  if (shm_time_->time_first_ == -1 || cur_time < shm_time_->time_first_) {
    shm_time_->time_first_ = cur_time;
    shm_time_->time_last_ = cur_time;
    queue_->clear();
  } else {
    queue_->push_back(cur_time - shm_time_->time_last_);
    shm_time_->time_last_ = cur_time;
    time_gap = cur_time - shm_time_->time_first_;
  }

  if (boost::numeric_cast<int>(queue_->size()) > window_size_ || time_gap >= kMaxTimeGap) {
    if (queue_->size() > kMinWindowSize) {
      queue_->pop_front();
      shm_time_->time_first_ = queue_->front();
    }
  }
}

HzStatus ShmHz::GetHz(TimeHz& time_hz, GetFlag flag) {
  (void)flag;
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(*mutex_);

  if (shm_time_->time_last_ ==
      time_last_print_) {  // msg have no new published msg
    no_msg_timeout_++;
    if (no_msg_timeout_ >= kMaxNoMsgTimeout) {  // msg have no new for a long
                                                // time, maybe sth wrong.
      queue_->clear();
      shm_time_->time_first_ = -1;
      no_msg_timeout_ = 0;
      return HzStatus::TIMEOUT;
    }
    return HzStatus::NO_NEW;
  }

  if (queue_->size() == 0) {
    no_msg_timeout_++;
    if (no_msg_timeout_ >= kMaxNoMsgTimeout) {
      return HzStatus::TIMEOUT;
    }
    return HzStatus::EMPTY;
  }

  int n = queue_->size();
  time_hz.window = n;
  double avg_dis = std::accumulate(queue_->begin(), queue_->end(), 0.0) / n;
  time_hz.rate = 0.0;
  if (avg_dis > 0) {
    time_hz.rate = 1.0 / avg_dis;
  }

  double times_sum = 0.0;
  for (auto const& v : (*queue_)) {
    times_sum += (v - avg_dis) * (v - avg_dis);
  }
  time_hz.std_dev = std::sqrt(times_sum / n);

  auto min_max = std::minmax_element(queue_->begin(), queue_->end());
  time_hz.min_delta = *min_max.first;
  time_hz.max_delta = *min_max.second;
  time_hz.last_time = shm_time_->time_last_;

  time_last_print_ = shm_time_->time_last_;

  no_msg_timeout_ = 0;
  return HzStatus::NORMAL;
}

void ShmHz::fini() {
  if (shm_mgr_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
  }

  if (flag_ == ShmFlag::WRITE) {
    std::string shm_name(name_);
    replace(shm_name.begin(), shm_name.end(), '/', ':');

    try {
      boost::interprocess::shared_memory_object::remove(shm_name.c_str());
    } catch (boost::interprocess::interprocess_exception& e) {
      LOG(ERROR) << "Delete shmHz failed name: " << shm_name
                 << " reason: " << e.what();
    }
  }
}

ShmHz::~ShmHz() { fini(); }

}  // namespace shm_stats

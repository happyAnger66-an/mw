#include "shm_stats/shm_cnts.h"
#include "shm_stats/shm_names.h"

#include <algorithm>
#include <numeric>
#include <sstream>
#include <glog/logging.h>

namespace shm_stats {

static constexpr int KNsToUs = 1000;
static constexpr int KUsToMs = 1000;

int32_t ShmCnts::open_for_read() {
  try {
    shm_mgr_ = new boost::interprocess::managed_shared_memory(
        boost::interprocess::open_only, shm_name_.c_str());
  } catch (boost::interprocess::interprocess_exception& e) {
    LOG(WARNING) << "Open shm: " << shm_name_.c_str()
                 << " read only failed !!! reason: " << e.what();
    return -1;
  }

  std::stringstream ss;
  ss << shm_name_ << "_record";
  record_ = shm_mgr_->find<ShmCntRecord>(ss.str().c_str()).first;

  if (!record_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Open shm record: " << shm_name_.c_str()
                 << "read only failed !!!";
    return -1;
  }

  ss.clear();
  ss << shm_name_ << "_mutex";
  mutex_ =
      shm_mgr_->find<boost::interprocess::interprocess_mutex>(ss.str().c_str())
          .first;
  if (!mutex_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Open shm record mutex: " << shm_name_.c_str()
                 << "read only failed !!!";
    return -1;
  }

  return 0;
}

std::string ShmCnts::GetNode() {
  if (node_.empty()) {
    node_ = shm_transport::shm_util::GetSegmentString(shm_mgr_, "node");
  }

  return node_;
}

std::string ShmCnts::GetTopic() {
  if (topic_.empty()) {
    topic_ = shm_transport::shm_util::GetSegmentString(shm_mgr_, "topic");
  }

  return topic_;
}

int ShmCnts::GetType() {
  std::string type_str;
  if (type_ == -1) {
    type_str = shm_transport::shm_util::GetSegmentString(shm_mgr_, "type");
    if (type_str == "pub") {
      type_ = 0;
    } else {
      type_ = 1;
    }
  }

  return type_;
}

int32_t ShmCnts::open_for_write() {
  fini();

  try {
    shm_mgr_ = new boost::interprocess::managed_shared_memory(
        boost::interprocess::create_only, shm_name_.c_str(), shm_size_);
  } catch (boost::interprocess::interprocess_exception& e) {
    LOG(WARNING) << "Create shm " << shm_name_.c_str()
                 << " only failed !!! reason: " << e.what();
    return -1;
  }

  std::stringstream ss;
  ss << shm_name_ << "_record";
  record_ = shm_mgr_->construct<ShmCntRecord>(ss.str().c_str())();

  if (!record_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Create shm record result failed: " << shm_name_;
    return -1;
  }

  ss.clear();
  ss << shm_name_ << "_mutex";
  mutex_ = shm_mgr_->construct<boost::interprocess::interprocess_mutex>(
      ss.str().c_str())();
  if (!mutex_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Create shm record mutex result failed: " << shm_name_;
    return -1;
  }

  shm_transport::shm_util::SetSegmentString(shm_mgr_, "node", node_);
  shm_transport::shm_util::SetSegmentString(shm_mgr_, "topic", topic_);
  if (type_ == 0) {
    shm_transport::shm_util::SetSegmentString(shm_mgr_, "type", "pub");
  } else {
    shm_transport::shm_util::SetSegmentString(shm_mgr_, "type", "sub");
  }

  clear_record(1);
  record_->last_time = -1;
  record_->update_time = -1;
  return 0;
}

ShmCntRecord ShmCnts::clear_record(int force) {
  ShmCntRecord old_record{};
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(*mutex_);

  {
    old_record = *record_;
    if (force != 1 && record_->delta_times < 1) {
      return old_record;
    }

    record_->times = 0;
    record_->delta_times = 0;
    record_->begin_time = -1;

    record_->min_delta = INT64_MAX;
    record_->max_delta = INT64_MIN;
    record_->min_delta_ts = 0;
    record_->max_delta_ts = 0;
    record_->sum_delta = 0;
    record_->avg_delta = 0;

    record_->min_sub_proc_delta = INT64_MAX;
    record_->max_sub_proc_delta = INT64_MIN;
    record_->min_sub_proc_ts = 0;
    record_->max_sub_proc_ts = 0;
    record_->sum_sub_proc = 0;
    record_->avg_sub_proc = 0;

    record_->min_sub_sched_delta = INT64_MAX;
    record_->max_sub_sched_delta = INT64_MIN;
    record_->min_sub_sched_ts = 0;
    record_->max_sub_sched_ts = 0;
    record_->sum_sub_sched = 0;
    record_->avg_sub_sched = 0;

    record_->min_ipc = INT64_MAX;
    record_->max_ipc = INT64_MIN;
    record_->min_ipc_ts = 0;
    record_->max_ipc_ts = 0;
    record_->sum_ipc = 0;
    record_->avg_ipc = 0;
  }
  return old_record;
}

int32_t ShmCnts::Open() {
  if (flag_ == ShmFlag::READ) {
    return open_for_read();
  } else if (flag_ == ShmFlag::WRITE) {
    return open_for_write();
  } else {
    LOG(WARNING) << "ShmCnts Unkown open flag " << static_cast<int>(flag_);
  }

  return -1;
}

void ShmCnts::AddRecord(const RecordTime& time) {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(*mutex_);

  /*  LOG(INFO) << "ShmCnts topic: " << topic_ << "type: " << type_ <<
     "recv_time "
              << time.recv_time << " proc_time: " << time.proc_time
              << " proc_min: " << record_->min_sub_proc_delta
              << " proc_max: " << record_->max_sub_proc_delta
              << " sched_time: " << time.sched_time
              << " sched_min: " << record_->min_sub_sched_delta
              << " sched_max: " << record_->max_sub_sched_delta;*/
  if (record_->last_time == -1) {
    record_->begin_time = time.recv_time;
  } else {
    int64_t delta_time = (time.recv_time - record_->last_time) / KNsToUs;  // us
    record_->sum_delta += delta_time;
    record_->delta_times++;
    if (delta_time < record_->min_delta) {
      record_->min_delta = delta_time;
      record_->min_delta_ts = time.recv_time;
    }

    if (delta_time > record_->max_delta) {
      record_->max_delta = delta_time;
      record_->max_delta_ts = time.recv_time;
    }
  }

  record_->times++;
  if (time.proc_time < record_->min_sub_proc_delta) {
    record_->min_sub_proc_delta = time.proc_time;
    record_->min_sub_proc_ts = time.recv_time;
  }

  if (time.proc_time > record_->max_sub_proc_delta) {
    record_->max_sub_proc_delta = time.proc_time;
    record_->max_sub_proc_ts = time.recv_time;
  }

  if (time.sched_time < record_->min_sub_sched_delta) {
    record_->min_sub_sched_delta = time.sched_time;
    record_->min_sub_sched_ts = time.recv_time;
  }

  if (time.sched_time > record_->max_sub_sched_delta) {
    record_->max_sub_sched_delta = time.sched_time;
    record_->max_sub_sched_ts = time.recv_time;
  }

  if (time.ipc_time < record_->min_ipc) {
    record_->min_ipc = time.ipc_time;
    record_->min_ipc_ts = time.recv_time;
  }

  if (time.ipc_time > record_->max_ipc) {
    record_->max_ipc = time.ipc_time;
    record_->max_ipc_ts = time.recv_time;
  }

  record_->sum_sub_proc += time.proc_time;
  record_->sum_sub_sched += time.sched_time;
  record_->sum_ipc += time.ipc_time;

  record_->last_time = time.recv_time;
  record_->update_time = time.recv_time;

  /*LOG(INFO) << "ShmCntsEnd topic: " << topic_ << "type: " << type_
            << "recv_time " << record_->last_time << "times " << record_->times
            << " sum_delta: " << record_->sum_delta
            << " proc_min: " << record_->min_sub_proc_delta
            << " proc_max: " << record_->max_sub_proc_delta
            << " sum_proc: " << record_->sum_sub_proc
            << " sum_sched: " << record_->sum_sub_sched
            << " sched_min: " << record_->min_sub_sched_delta
            << " sched_max: " << record_->max_sub_sched_delta;*/
}

ShmCntRecord ShmCnts::GetRecord() {
  ShmCntRecord ret;
  ret = clear_record();

  if (ret.delta_times > 0) {
    ret.avg_delta =
        (static_cast<float>(ret.sum_delta / ret.delta_times)) / KUsToMs;
  }

  if (ret.times > 0) {
    ret.avg_sub_proc =
        static_cast<float>(ret.sum_sub_proc / ret.times) / KUsToMs;
    ret.avg_sub_sched =
        static_cast<float>(ret.sum_sub_sched / ret.times) / KUsToMs;
    ret.avg_ipc = static_cast<float>(ret.sum_ipc / ret.times);
  }

  return ret;
}

void ShmCnts::fini() {
  if (shm_mgr_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
  }

  if (flag_ == ShmFlag::WRITE) {
    try {
      boost::interprocess::shared_memory_object::remove(shm_name_.c_str());
    } catch (boost::interprocess::interprocess_exception& e) {
      LOG(ERROR) << "Delete shmRecord failed name: " << shm_name_
                 << " reason: " << e.what();
    }
  }
}

ShmCnts::~ShmCnts() { fini(); }

}  // namespace shm_stats

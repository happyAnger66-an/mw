#include "mw_shm/shm_stats/shm_thread.h"
#include "mw_shm/shm_stats/shm_names.h"

#include <algorithm>
#include <numeric>
#include <sstream>
#include <glog/logging.h>

namespace shm_stats {

static constexpr int KNsToUs = 1000;
static constexpr int KUsToMs = 1000;

bool ShmThreadInfo::get_shm_size(const std::string& shm_name) {
  std::string shm_path = "/dev/shm/" + shm_name;
  struct stat statbuf;
  int ret = stat(shm_path.c_str(), &statbuf);

  return ret == 0 && statbuf.st_size > 0;
}

int32_t ShmThreadInfo::open_for_read() {
  shm_name_ = node_name_;
  if (!get_shm_size(shm_name_)) {
    return -1;
  }

  try {
    shm_mgr_ = new boost::interprocess::managed_shared_memory(
        boost::interprocess::open_only, shm_name_.c_str());
  } catch (boost::interprocess::interprocess_exception& e) {
    LOG(WARNING) << "Open threads shm: " << shm_name_.c_str()
                 << " read only failed !!! reason: " << e.what();
    return -1;
  }

  std::stringstream ss;
  ss << shm_name_ << "_process_info";
  process_info_ = shm_mgr_->find<ShmProcessInfo>(ss.str().c_str()).first;

  if (!process_info_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Open shm threads: " << shm_name_.c_str()
                 << "read only failed !!!";
    return -1;
  }

  ss.clear();
  ss << shm_name_ << "_threads_info";
  threads_vector_ =
      shm_mgr_->find<thread_info_vector_type>(ss.str().c_str()).first;
  if (!threads_vector_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Open shm threads vector result failed: " << shm_name_;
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
    LOG(WARNING) << "Open shm threads mutex: " << shm_name_.c_str()
                 << "read only failed !!!";
    return -1;
  }

  return 0;
}

int32_t ShmThreadInfo::open_for_write() {
  fini();

  try {
    shm_mgr_ = new boost::interprocess::managed_shared_memory(
        boost::interprocess::create_only, shm_name_.c_str(), shm_size_);
  } catch (boost::interprocess::interprocess_exception& e) {
    LOG(WARNING) << "Create threads shm " << shm_name_.c_str()
                 << " only failed !!! reason: " << e.what();
    return -1;
  }

  std::stringstream ss;
  ss << shm_name_ << "_process_info";
  process_info_ = shm_mgr_->construct<ShmProcessInfo>(ss.str().c_str())();
  if (!process_info_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Create shm threads result failed: " << shm_name_;
    return -1;
  }

  process_info_->pid = getpid();
  process_info_->update_timestamp = -1;

  ss.clear();
  ss << shm_name_ << "_threads_info";
  thread_info_type_allocator alloc_inst(shm_mgr_->get_segment_manager());
  threads_vector_ = shm_mgr_->construct<thread_info_vector_type>(
      ss.str().c_str())(alloc_inst);
  if (!threads_vector_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Create shm threads vector result failed: " << shm_name_;
    return -1;
  }

  ss.clear();
  ss << shm_name_ << "_mutex";
  mutex_ = shm_mgr_->construct<boost::interprocess::interprocess_mutex>(
      ss.str().c_str())();
  if (!mutex_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    LOG(WARNING) << "Create shm threads mutex result failed: " << shm_name_;
    return -1;
  }

  LOG(INFO) << "Create shm threads" << shm_name_.c_str() << " success !!!";
  return 0;
}

int32_t ShmThreadInfo::Open() {
  if (flag_ == ShmFlag::READ) {
    shm_name_ = node_name_;
    return open_for_read();
  } else if (flag_ == ShmFlag::WRITE) {
    shm_name_ = shm_stats::GetShmThreadsNames(node_name_);
    return open_for_write();
  } else {
    LOG(WARNING) << "ShmThreadInfo Unkown open flag "
                 << static_cast<int>(flag_);
  }

  return -1;
}

void ShmThreadInfo::AddThread(pid_t tid, ThreadType type) {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(*mutex_);

  for (auto iter = threads_vector_->begin(); iter != threads_vector_->end();) {
    if (iter->first == tid) {
      type = static_cast<ThreadType>(
          (static_cast<int>(iter->second) | static_cast<int>(type)));
      iter = threads_vector_->erase(iter);
      break;
    }
    iter++;
  }

  threads_vector_->push_back(thread_info_type((int)tid, (int)type));
}

std::vector<std::pair<int, int>> ShmThreadInfo::GetThreads(int& pid) {
  std::vector<std::pair<int, int>> threads;
  {
    boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
        lock(*mutex_);
    for (const auto& iter : *threads_vector_) {
      threads.push_back(std::pair<int, int>(iter.first, iter.second));
    }
  }

  pid = process_info_->pid;
  return threads;
}

void ShmThreadInfo::fini() {
  if (shm_mgr_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
  }

  if (flag_ == ShmFlag::WRITE) {
    try {
      boost::interprocess::shared_memory_object::remove(shm_name_.c_str());
    } catch (boost::interprocess::interprocess_exception& e) {
      LOG(ERROR) << "Delete shmThreads failed name: " << shm_name_
                 << " reason: " << e.what();
    }
  }
}

ShmThreadInfo::~ShmThreadInfo() { fini(); }

}  // namespace shm_stats

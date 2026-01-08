#pragma once

#include <pthread.h>

#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "shm_thread.h"

namespace shm_stats {

class ShmThreadMgr {
 public:
  typedef std::vector<std::string> ThreadShmVec;
  ShmThreadMgr() {}
  static std::shared_ptr<ShmThreadMgr> Instance() {
    pthread_once(&once, &ShmThreadMgr::init);
    return threads_mgr;
  }

  int32_t AddThread(const std::string &node_name, pid_t tid, ThreadType type);
  int32_t AddCurrentThread(ThreadType type);
  int GetThreads(const std::string &shm_name,
                 std::vector<std::pair<int, int>> &threads, int &pid);
  static int GetAllThreadShm(ThreadShmVec &vec);

 private:
  static void init() { threads_mgr = std::make_shared<ShmThreadMgr>(); }
  static pthread_once_t once;
  static std::shared_ptr<ShmThreadMgr> threads_mgr;
  std::mutex wlock_;
  std::shared_ptr<shm_stats::ShmThreadInfo> write_thread_ = nullptr;
};

}  // namespace shm_stats
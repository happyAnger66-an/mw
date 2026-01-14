#include <pthread.h>
#include <sys/syscall.h>
#include <sys/types.h>

#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include <glog/logging.h>
#include "absl/strings/str_cat.h"
#include "mw_comm/proc_stat.h"
#include "mw_shm/shm_stats/shm_thread_mgr.h"
#include "mw_shm/shm_transport/shm_util.h"

namespace shm_stats {

pthread_once_t ShmThreadMgr::once = PTHREAD_ONCE_INIT;
std::shared_ptr<ShmThreadMgr> ShmThreadMgr::threads_mgr = nullptr;

int32_t ShmThreadMgr::AddThread(const std::string &node_name, pid_t tid,
                                ThreadType type) {
  if (!write_thread_) {
    std::lock_guard<std::mutex> guard(wlock_);
    if (!write_thread_) {
      auto write_thread_tmp = std::make_shared<shm_stats::ShmThreadInfo>(
          node_name, shm_stats::ShmFlag::WRITE);
      if (write_thread_tmp == nullptr || 0 != write_thread_tmp->Open()) {
        LOG(WARNING) << "failed to create write shm thread" << node_name
                     << "\n";
        return -1;
      }
      write_thread_ = write_thread_tmp;
    }
  }

  write_thread_->AddThread(tid, type);
  return 0;
}

int32_t ShmThreadMgr::AddCurrentThread(ThreadType type) {
  static pid_t pid = getpid();
  pid_t tid = (pid_t)syscall(__NR_gettid);
  std::string comm;
  if (!mw_comm::ProcStat::Comm(pid, comm)) {
    return -1;
  }

  static std::string name = absl::StrCat(comm, "_", pid);
  return AddThread(name, tid, type);
}

int ShmThreadMgr::GetThreads(const std::string &shm_name,
                             std::vector<std::pair<int, int>> &threads,
                             int &pid) {
  auto thread_info = std::make_shared<shm_stats::ShmThreadInfo>(
      shm_name, shm_stats::ShmFlag::READ);
  if (thread_info == nullptr || 0 != thread_info->Open()) {
    LOG(WARNING) << "failed to create read shm thread" << shm_name << "\n";
    return -1;
  }

  threads = thread_info->GetThreads(pid);
  return 0;
}

int ShmThreadMgr::GetAllThreadShm(ThreadShmVec &vec) {
  DIR *shm_dir = opendir("/dev/shm");
  if (shm_dir == NULL) {
    return -1;
  }

  struct dirent *entry;
  std::string suffix("_threads");
  while ((entry = readdir(shm_dir)) != NULL) {
    std::string shm_name(entry->d_name);

    if (shm_name == "." || shm_name == "..") {
      continue;
    }

    if (!shm_transport::shm_util::EndWith(shm_name, suffix)) {
      continue;
    }

    vec.push_back(shm_name);
  }

  closedir(shm_dir);
  return 0;
}

}  // namespace shm_stats

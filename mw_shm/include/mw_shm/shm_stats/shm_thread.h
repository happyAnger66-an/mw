#pragma once

#include <string>
#include <vector>

#include <boost/interprocess/allocators/allocator.hpp>
#include <boost/interprocess/containers/map.hpp>
#include <boost/interprocess/containers/string.hpp>
#include <boost/interprocess/containers/vector.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>

#include "mw_shm/shm_stats/shm_hz.h"

namespace shm_stats {

enum class ThreadType {
  THREAD_INIT,
  THREAD_PUB = 1,
  THREAD_SUB = 2,
  THREAD_TIMER = 4,
  THREAD_ASYNC_LOG = 8,
  THREAD_EVT = 16,
  THREAD_UNKOWN
};

struct ShmProcessInfo {
  int pid;
  int64_t update_timestamp;
};

using namespace boost::interprocess;

typedef managed_shared_memory::segment_manager segment_manager_t;

typedef std::pair<int, int> thread_info_type;
typedef allocator<thread_info_type, segment_manager_t>
    thread_info_type_allocator;
typedef vector<thread_info_type, thread_info_type_allocator>
    thread_info_vector_type;

class ShmThreadInfo {
 public:
  explicit ShmThreadInfo(const std::string &node_name, ShmFlag flag)
      : node_name_(node_name), flag_(flag) {
    shm_size_ = 2 * 8192;
  }
  ~ShmThreadInfo();
  int32_t Open();
  bool Close();
  void AddThread(pid_t tid, ThreadType type);
  void AddCurrentThread(ThreadType type);
  std::vector<std::pair<int, int>> GetThreads(int &pid);

 private:
  std::string node_name_;
  std::string shm_name_;
  int32_t shm_size_;
  ShmFlag flag_;
  ShmProcessInfo *process_info_;
  thread_info_vector_type *threads_vector_;
  int32_t open_for_write();
  int32_t open_for_read();
  bool get_shm_size(const std::string &shm_name);
  void fini();
  boost::interprocess::managed_shared_memory *shm_mgr_ = nullptr;
  boost::interprocess::interprocess_mutex *mutex_ = nullptr;
  boost::interprocess::interprocess_mutex *comm_mutex_ = nullptr;
};

}  // namespace shm_stats

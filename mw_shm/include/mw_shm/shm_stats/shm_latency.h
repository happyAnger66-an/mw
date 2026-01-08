#pragma once

#include <memory>
#include <string>

#include <boost/interprocess/allocators/allocator.hpp>
#include <boost/interprocess/containers/deque.hpp>
#include <boost/interprocess/containers/string.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/sync/interprocess_condition.hpp>
#include <boost/interprocess/sync/interprocess_mutex.hpp>
#include <boost/interprocess/sync/scoped_lock.hpp>

#include "shm_hz.h"

namespace shm_stats {

typedef boost::interprocess::allocator<
    int64_t, boost::interprocess::managed_shared_memory::segment_manager>
    ShmInt64Allocator;
typedef boost::interprocess::deque<int64_t, ShmInt64Allocator> ShmLatQueue;

struct LatInfo {
  int64_t rate;
  int64_t min_delta;
  int64_t max_delta;
  double std_dev;
  int64_t last_time;
  int32_t window;
};

enum class LatStatus {
  NORMAL,
  NO_CFG,
  NOT_EXIST,
  EMPTY,
  NO_NEW,
  ERROR,
  TIMEOUT,
  UNKOWN
};

class ShmLat {
  struct ShmTime {
    int64_t time_first_;
    int64_t time_last_;
    int32_t window_size_;
  };

 public:
  explicit ShmLat(const std::string &name, ShmFlag flag, int shm_size = 4096,
                  int32_t window_size = 10)
      : name_(name),
        flag_(flag),
        shm_size_(shm_size),
        window_size_(window_size) {}
  ~ShmLat();
  int32_t Open();
  bool Close();
  void AddSample(int64_t data);
  LatStatus GetLatInfo(LatInfo &lat_info, GetFlag flag = GetFlag::RESET);

 private:
  void fini();
  int32_t open_for_write();
  int32_t open_for_read();
  std::string name_;
  ShmFlag flag_;
  int32_t shm_size_ = 4096;
  int32_t window_size_ = -1;
  int64_t time_last_print_ = -1;
  int32_t no_msg_timeout_ = 0;
  ShmTime *shm_time_ = nullptr;
  boost::interprocess::managed_shared_memory *shm_mgr_ = nullptr;
  boost::interprocess::interprocess_mutex *mutex_ = nullptr;
  ShmLatQueue *queue_ = nullptr;
};

}  // namespace shm_stats
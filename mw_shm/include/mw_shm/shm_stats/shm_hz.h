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

namespace shm_stats {

typedef boost::interprocess::allocator<
    double, boost::interprocess::managed_shared_memory::segment_manager>
    ShmDoubleAllocator;
typedef boost::interprocess::deque<double, ShmDoubleAllocator> ShmQueue;

struct TimeHz {
  double rate;
  double min_delta;
  double max_delta;
  double std_dev;
  double last_time;
  int32_t window;
};

constexpr double kNsToS = 1000 * 1000 * 1000;
constexpr int32_t kMaxNoMsgTimeout = 10;

enum class ShmFlag { WRITE, READ, MAX };
enum class GetFlag { NORMAL, RESET, MAX };
enum class HzStatus {
  NORMAL,
  NO_CFG,
  NOT_EXIST,
  EMPTY,
  NO_NEW,
  ERROR,
  TIMEOUT,
  UNKOWN
};

class ShmHz {
  struct ShmTime {
    double time_first_;
    double time_last_;
    int32_t window_size_;
  };

 public:
  explicit ShmHz(const std::string &name, ShmFlag flag,
                 int32_t window_size = 100)
      : name_(name), flag_(flag), window_size_(window_size) {
    shm_size_ = window_size * 8 * 2 + 8192;
  }
  ~ShmHz();
  int32_t Open();
  bool Close();
  void AddSample(double data);
  HzStatus GetHz(TimeHz &time_hz, GetFlag flag = GetFlag::RESET);

 private:
  void fini();
  int32_t open_for_write();
  int32_t open_for_read();
  std::string name_;
  ShmFlag flag_;
  int32_t shm_size_ = 65536;
  int32_t window_size_ = -1;
  double time_last_print_ = -1;
  int32_t no_msg_timeout_ = 0;
  ShmTime *shm_time_ = nullptr;
  boost::interprocess::managed_shared_memory *shm_mgr_ = nullptr;
  boost::interprocess::interprocess_mutex *mutex_ = nullptr;
  ShmQueue *queue_ = nullptr;
};

}  // namespace shm_stats
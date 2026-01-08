#pragma once
#include <math.h>
#include <pthread.h>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <map>

#include <boost/chrono.hpp>
#include <boost/interprocess/allocators/allocator.hpp>
#include <boost/interprocess/containers/deque.hpp>
#include <boost/interprocess/containers/map.hpp>
#include <boost/interprocess/containers/string.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/sync/interprocess_condition.hpp>
#include <boost/interprocess/sync/interprocess_mutex.hpp>
#include <boost/interprocess/sync/scoped_lock.hpp>

namespace mw {
namespace shm_probe {

typedef boost::interprocess::allocator<
    char, boost::interprocess::managed_shared_memory::segment_manager>
    ShmCharAllocator;
typedef boost::interprocess::basic_string<char, std::char_traits<char>,
                                          ShmCharAllocator>
    SHMString;

enum class TransportStatus {
  INIT = 0,
  OPEN = 1,
  WRITING = 2,
  READING = 3,
  IDLE = 4,
  CLOSED = 5,
};

class ShmSegmentStats {
  struct transport {
    int flag;
    int64_t uuid;
    int pid;
    int64_t write_msgs;
    int64_t read_msgs;
    int64_t write_bytes;
    int64_t read_bytes;
    TransportStatus status;
    boost::chrono::steady_clock::time_point last_write_timestamp;
    boost::chrono::steady_clock::time_point last_read_timestamp;
  };

  typedef boost::interprocess::allocator<
      transport, boost::interprocess::managed_shared_memory::segment_manager>
      ShmTcAllocator;

  typedef std::pair<const int64_t, transport> ShmValueType;
  typedef boost::interprocess::allocator<
      ShmValueType, boost::interprocess::managed_shared_memory::segment_manager>
      ShmMapAllocator;

  typedef boost::interprocess::map<int64_t, transport, std::less<int64_t>,
                                   ShmMapAllocator>
      ShmMap;

 public:
  ShmSegmentStats(const std::string &topic) : topic_(topic) {}
  ~ShmSegmentStats() {}
  int Open(int flag);
  int Close();
  int AddTransport(int64_t uuid, int pid, int flag);
  int DelTransport(int64_t uuid);
  int AddWriteBytes(int64_t uuid, int32_t bytes);
  int AddReadBytes(int64_t uuid, int32_t bytes);
  std::vector<transport> GetAllTransports();

 private:
  std::string topic_;
  int flag_ = -1;
  ShmMap *all_connections_;
  boost::interprocess::managed_shared_memory *shm_mgr_ = nullptr;
  boost::interprocess::interprocess_mutex *mutex_ = nullptr;
  int open_for_write();
  int open_for_read();
};

class ShmStastics {
 public:
  ShmStastics() = default;
  static std::shared_ptr<ShmStastics> Instance() {
    pthread_once(&once, &ShmStastics::init);
    return shm_stastics;
  }

  int StatOpen(const std::string &topic, int64_t uuid, int pid, int flag);
  int StatWrite(const std::string &topic, int64_t uuid, int bytes);
  int StatRead(const std::string &topic, int64_t uuid, int bytes);
  int StatClose(const std::string &topic, int64_t uuid, int flag);

 private:
  static void init() { shm_stastics = std::make_shared<ShmStastics>(); }
  static std::shared_ptr<ShmStastics> shm_stastics;
  static pthread_once_t once;
  std::map<std::string, std::shared_ptr<ShmSegmentStats>> all_seg_stats_;

  std::mutex mutex_;
  std::shared_ptr<ShmSegmentStats> find_seg_stats(const std::string &topic);
  int create_seg_stats(const std::string &topic);
};

}  // namespace shm_probe
}  // namespace mw
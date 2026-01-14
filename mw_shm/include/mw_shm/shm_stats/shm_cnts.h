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
#include "mw_shm/shm_transport/shm_util.h"

namespace shm_stats {

struct RecordTime {
  int64_t recv_time{};
  int64_t sched_time{};
  int64_t proc_time{};
  int64_t ipc_time{};
};

struct ShmCntRecord {
  int times;
  int delta_times;
  int64_t begin_time;
  int64_t last_time;
  int64_t update_time;          // 更新时间
  int64_t min_delta;            // 最小间隔
  int64_t min_delta_ts;         // 最小间隔时间戳
  int64_t max_delta;            // 最大间隔
  int64_t max_delta_ts;         // 最大间隔时间戳
  int64_t sum_delta;            // 总间隔
  float avg_delta;              // 平均间隔
  int64_t min_sub_proc_delta;   // 最小sub耗时
  int64_t min_sub_proc_ts;      // 最小sub时间戳
  int64_t max_sub_proc_delta;   // 最大sub耗时
  int64_t max_sub_proc_ts;      // 最大sub时间戳
  int64_t sum_sub_proc;         // 总sub耗时
  float avg_sub_proc;           // 平均sub处理处理
  int64_t min_sub_sched_delta;  // 最小sub调度耗时
  int64_t min_sub_sched_ts;     // 最小sub调度时间戳
  int64_t max_sub_sched_delta;  // 最大sub调度耗时
  int64_t max_sub_sched_ts;     // 最大sub调度时间戳
  int64_t sum_sub_sched;        // 总调度时间
  float avg_sub_sched;          // 平均调度时间
  int64_t min_ipc;              // 最小ipc调度耗时
  int64_t min_ipc_ts;           // 最小ipc调度时间戳
  int64_t max_ipc;              // 最大ipc调度耗时
  int64_t max_ipc_ts;           // 最大ipc调度时间戳
  int64_t sum_ipc;              // 总ipc时间
  float avg_ipc;                // 平均ipc时间
};

class ShmCnts {
 public:
  explicit ShmCnts(const std::string &node, const std::string &topic,
                   const std::string &shm_name, int type, ShmFlag flag)
      : node_(node),
        topic_(topic),
        shm_name_(shm_name),
        type_(type),
        flag_(flag) {
    shm_size_ = 8 * 1024;
  }
  explicit ShmCnts(const std::string &shm_name, ShmFlag flag)
      : shm_name_(shm_name), flag_(flag) {
    shm_size_ = 8 * 1024;
  }
  ~ShmCnts();
  int32_t Open();
  bool Close();
  void AddRecord(const RecordTime &time);
  ShmCntRecord GetRecord();
  std::string GetNode();
  std::string GetTopic();
  int GetType();

 private:
  void fini();
  ShmCntRecord clear_record(int force = 0);
  int32_t open_for_write();
  int32_t open_for_read();
  std::string node_;
  std::string topic_;
  std::string shm_name_;
  int type_ = -1;
  ShmFlag flag_;
  int32_t shm_size_ = 65536;
  int64_t time_last_print_ = -1;
  ShmCntRecord *record_;
  boost::interprocess::managed_shared_memory *shm_mgr_ = nullptr;
  boost::interprocess::interprocess_mutex *mutex_ = nullptr;
};

}  // namespace shm_stats

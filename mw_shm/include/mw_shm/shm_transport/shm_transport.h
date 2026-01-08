#pragma once

#include <string>

#include <boost/chrono.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/sync/file_lock.hpp>

#include "shm_probe/shm_probe.h"
#include "shm_transport/shm_ringbuffer.h"
#include "shm_transport/shm_segment.h"
#include "shm_transport/shm_util.h"

namespace shm_transport {

enum class OpenFlag { READ = 0, WRITE = 1, RW = 2, UNKOWN };
enum class TsStatus { UNKOWN, NOT_EXIST, READY, INVALID, ERROR };

class ShmTransport {
 public:
  ShmTransport(const std::string &name, OpenFlag open_flag,
               uint32_t msg_size = 0, uint32_t queue_size = 0)
      : name_(name),
        open_flag_(open_flag),
        msg_size_(msg_size),
        queue_size_(queue_size) {
    auto ns = boost::chrono::duration_cast<boost::chrono::nanoseconds>(
        boost::chrono::steady_clock::now().time_since_epoch());
    uuid_ = ns.count();
  }

  TsStatus Open(const std::string &md5sum = "",
                const std::string &datatype = "",
                const std::string &msg_def = "");
  int32_t Write(const uint8_t *data, uint32_t data_len);
  int32_t Read(ShmReadFunc read_func);
  template <typename M>
  int32_t Read(M read_func) {
    int32_t read_len = shm_mgr_->shm_segment->ReadData(
        read_func, last_read_index_, ring_buffer_);
    if (read_len > 0) {
      mw::shm_probe::ShmStastics::Instance()->StatRead(name_, uuid_,
                                                          read_len);
    }
    return read_len;
  }
  void Close();
  std::string get_md5sum() { return md5sum_; }
  std::string get_datatype() { return datatype_; }
  std::string get_msg_def() { return msg_def_; }

 private:
  std::string name_;
  int64_t uuid_;
  int32_t pid_;
  OpenFlag open_flag_;
  uint32_t msg_size_;
  uint32_t queue_size_;
  int32_t last_read_index_ = -1;
  std::string md5sum_;
  std::string datatype_;
  std::string msg_def_;
  std::shared_ptr<shm_util::ShmMgr> shm_mgr_ = nullptr;
  ShmRingBuffer ring_buffer_;
  int flock_fd_ = -1;
  int32_t create_lock_file(const std::string &name);
  int32_t read_lock_file(const std::string &name);
  int32_t test_lock_file(const std::string &name);
  TsStatus open_for_read(const std::string &md5sum, const std::string &datatype,
                         const std::string &msg_def);
  TsStatus open_for_write(const std::string &md5sum,
                          const std::string &datatype,
                          const std::string &msg_def);
  bool is_publisher_self(const std::string &name);
};

}  // namespace shm_transport

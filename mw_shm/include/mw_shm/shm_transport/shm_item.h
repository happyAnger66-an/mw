#pragma once

#include <boost/date_time/posix_time/posix_time.hpp>
#include <boost/interprocess/allocators/allocator.hpp>
#include <boost/interprocess/containers/string.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/sync/interprocess_condition.hpp>
#include <boost/interprocess/sync/interprocess_mutex.hpp>
#include <boost/interprocess/sync/scoped_lock.hpp>

#include <glog/logging.h>

#include <inttypes.h>
#include <setjmp.h>
#include <signal.h>
#include <time.h>

namespace shm_transport {

using ShmReadFunc = int32_t (*)(uint8_t*, uint32_t);

const int KB = 1024;
const int MB = 1024 * KB;
const int kShmUtilSegNameSize = 1000;  // Util segment name temp size
const float kShmItemSizeRatio =
    3;  // Allocated size compared to msg size for each item, default 1.5
const int kShmSegNameTempSize = KB;        // Util segment name temp size
const int32_t kShmSegWroteNum = -2;        // Reallocated flag
const uint64_t kShmItemMaxSize = 12 * MB;  // Item max size, Bit
const uint64_t kShmItemSize = 2 * MB;      // Item size, Bit
const uint64_t kShmSegSize = 3 * MB;       // Segment size, Bit
const uint32_t kShmItemMutexTimeOutSec = 1;

/**
 * \brief Class for Shared Memory Item, which is defined to describer the
 * item. One Item can be write/read in different process.
 *
 */
class ShmItem {
 public:
  static const int32_t kRWLockFree;
  static const int32_t kWriteExclusive;
  static const int32_t kMaxTryLockTimes;

  ShmItem();

  ShmItem(bool write_flag, uint32_t reading_cnt, uint32_t msg_size,
          uint32_t alloc_size)
      : writing_flag_(write_flag),
        reading_cnt_(reading_cnt),
        msg_size_(msg_size),
        alloc_size_(alloc_size) {}

  virtual ~ShmItem() {}

  bool try_read_lock();
  void read_unlock();

  bool try_write_lock();
  void write_unlock();
  /**
   * \brief Try reserve block for write
   *
   * Return result for try, true or false
   */
  bool try_wlock();

  /**
   * \brief Try reserve block for read
   *
   * Return result for try, true or false
   */
  bool try_rlock();

  /**
   * \brief Release reserve block for write
   *
   */
  void wlock_unlock();

  /**
   * \brief Release reserve block for read
   *
   */
  void rlock_unlock();

  /**
   * \brief Write to item
   *
   * @param data: write data
   * @param msg: msg waited to be wrote
   * Return write result, true or false
   */
  bool write_to_item(const uint8_t* data, uint32_t data_len, uint8_t* buffer);

  /**
   * \brief Read from item
   *
   * @param read_func: read func passed by caller
   * Return read result, true or false
   */
  bool read_from_item(ShmReadFunc read_func, uint8_t* buffer);

  template <typename M>
  int32_t read_from_item(M read_func, uint8_t* buffer) {
    if (!(read_func(buffer, msg_size_))) {
      return msg_size_;
    }
    return -1;
  }

  std::atomic<int32_t> lock_num_ = {0};

 private:
  inline uint64_t get_alloc_size() { return alloc_size_; }

  // Mutex to protect access to writing_flag_, reading_cnt_
  boost::interprocess::interprocess_mutex write_read_mutex_;
  // When use conservative mechanism, publisher notified subscribers after
  // writing msg
  boost::interprocess::interprocess_condition read_cond_;

  bool writing_flag_;
  uint32_t reading_cnt_;
  uint64_t msg_size_;
  uint64_t alloc_size_;
};

}  // namespace shm_transport

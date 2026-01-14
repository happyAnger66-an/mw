#include "mw_shm/shm_transport/shm_item.h"
#include <sstream>

namespace shm_transport {

const int32_t ShmItem::kRWLockFree = 0;
const int32_t ShmItem::kWriteExclusive = -1;
const int32_t ShmItem::kMaxTryLockTimes = 5;

/**************************************************************************************
 * Public function in ShmItem
 **************************************************************************************/
bool ShmItem::try_wlock() {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(write_read_mutex_);

  // Block is not available for write
  if (writing_flag_ || reading_cnt_) {
    return false;
  }

  // Block is available for write
  writing_flag_ = true;
  return true;
}

bool ShmItem::try_write_lock() {
  int32_t rw_lock_free = kRWLockFree;
  if (!lock_num_.compare_exchange_weak(rw_lock_free, kWriteExclusive,
                                       std::memory_order_acq_rel,
                                       std::memory_order_relaxed)) {
    LOG(INFO) << "lock num: " << lock_num_.load();
    return false;
  }
  return true;
}

void ShmItem::write_unlock() { lock_num_.fetch_add(1); }

bool ShmItem::try_read_lock() {
  int32_t lock_num = lock_num_.load();
  if (lock_num < kRWLockFree) {
    LOG(INFO) << "ShmItem is being written.";
    return false;
  }

  int32_t try_times = 0;
  while (!lock_num_.compare_exchange_weak(lock_num, lock_num + 1,
                                          std::memory_order_acq_rel,
                                          std::memory_order_relaxed)) {
    ++try_times;
    if (try_times == kMaxTryLockTimes) {
      LOG(INFO) << "fail to add read lock num, curr num: " << lock_num;
      return false;
    }

    lock_num = lock_num_.load();
    if (lock_num < kRWLockFree) {
      LOG(INFO) << "block is being written.";
      return false;
    }
  }
  return true;
}

void ShmItem::read_unlock() { lock_num_.fetch_sub(1); }

bool ShmItem::try_rlock() {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(write_read_mutex_);

  // Block is not available for read
  if (writing_flag_) {
    return false;
  }

  // Block is available for read
  ++reading_cnt_;
  return true;
}

void ShmItem::wlock_unlock() {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(write_read_mutex_);

  writing_flag_ = false;
}

void ShmItem::rlock_unlock() {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(write_read_mutex_);

  --reading_cnt_;
}

bool ShmItem::write_to_item(const uint8_t *data, uint32_t data_len,
                            uint8_t *buffer) {
  //  LOG(INFO) << "Write data start!!!";

  if (data_len >= alloc_size_) {
    LOG(ERROR) << "Msg size overflows the item, write data failed"
               << " alloc_size: " << alloc_size_ << " data_len: " << data_len;
    return false;
  }

  // Serialize msg to block
  /* std::strstream ss;
   ss << "Write data to " << (int64_t)buffer << " Bits [" << data_len << "]";
   LOG(INFO) << ss.str();*/
  memcpy(buffer, data, data_len);
  msg_size_ = data_len;

  return true;
}

bool ShmItem::read_from_item(ShmReadFunc read_func, uint8_t *buffer) {
  if (!read_func(buffer, msg_size_)) {
    return true;
  }
  return false;
}

}  // namespace shm_transport

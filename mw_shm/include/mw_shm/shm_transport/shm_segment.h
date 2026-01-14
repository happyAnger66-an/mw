#pragma once

#include <thread>

#include "mw_shm/shm_transport/shm_item.h"
#include "mw_shm/shm_transport/shm_ringbuffer.h"

namespace shm_transport {

static constexpr int kMaxReadWaitTimes = 200;
/**
 * \brief Class for Shared Memory Segment, which is defined to describer the
 * segment
 *
 */
class ShmSegment {
 public:
  ShmSegment(uint32_t queue_size = 0)
      : last_index_(-1), queue_size_(queue_size) {}

  virtual ~ShmSegment() {}

  /**
   * \brief Init all items from publisher, before publisher write fisrt msg
   *
   * @param segment: segment pointer
   * Return init result, true or false
   */
  bool InitItemsForWrite(boost::interprocess::managed_shared_memory*& segment,
                         uint32_t msg_size, ShmRingBuffer& ring_buffer);

  bool InitItemsForRead(boost::interprocess::managed_shared_memory*& segment,
                        ShmRingBuffer& ring_buffer);

  /**
   * \brief Write data to item for shm publisher
   *
   * @param msg: msg waited to be wrote
   * @param msg_len: msg len
   * Return write result, true or false
   */
  bool WriteData(const uint8_t* msg, uint32_t msg_len,
                 ShmRingBuffer& ring_buffer);

  template <typename M>
  int32_t ReadData(M read_func, int32_t& last_read_index,
                   ShmRingBuffer& ring_buffer) {
    //   LOG(INFO) << "Read radical start!";

    int32_t item_index;

    {
      // Lock mutex_ in segment
      // LOG(INFO) << "ShmSegment ReadData last_read_index:" << last_read_index;

      // boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      //    segment_lock(mutex_);

      // Item needs to be reallocated
      if (last_index_.load() == kShmSegWroteNum) {
        LOG(WARNING) << "ShmSegment ReadData Item not allocated!!!";
        return -1;
      }

      int try_read_times = 0;
      item_index = last_index_.load();
      // Block is not available for read, or item has been read
      while (item_index == -1 || item_index == last_read_index) {
        // LOG(INFO) << "ReadData Item last_index: [ " << last_index_
        //          << " ] is not available, or has been read";

        // Define wait timeout
        /*boost::posix_time::ptime max_wait =
            boost::posix_time::microsec_clock::local_time() +
            boost::posix_time::seconds(kShmItemMutexTimeOutSec);

        boost::posix_time::ptime max_wait =
            boost::posix_time::microsec_clock::universal_time() +
            boost::posix_time::seconds(kShmItemMutexTimeOutSec);

        // Wait publisher wrote timeout
        // LOG(INFO) << "ShmSegment ReadData Wait item [ " << last_index_ << "]
        // "
        //         << " waited: " << max_wait;
        if (!last_index_cond_.timed_wait(segment_lock, max_wait)) {
          // LOG(INFO) << "ReadData Wait radical publisher wrote topic, item: [
          // "
          //         << last_index_ << " ] timeout";
          return -1;
        }
        // LOG(INFO) << "ReadData Wait End " << last_index_; */

        if (try_read_times == kMaxReadWaitTimes) {
          return -1;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        try_read_times++;
        item_index = last_index_.load();
      }

      // Reserve next readable item failed
      if (!reserve_readable_item(ring_buffer, item_index)) {
        return -1;
      }
    }

    // Get descriptor current pointer
    ShmItem* descriptors_curr = ring_buffer.items_desc + item_index;

    // Read from item
    int32_t result = descriptors_curr->read_from_item(
        read_func, ring_buffer.addrs[item_index]);

    // Release reserve item, after we have read from item
    descriptors_curr->read_unlock();

    // Check read result, if failed, return; if succeed, continue
    if (!result) {
      return -1;
    }

    // Set last read num
    last_read_index = item_index;

    // LOG(INFO) << "ShmSegment ReadData item [ " << last_read_index << " ]
    // end!
    // ";

    return result;
  }

  /**
   * \brief Set last_index_, after publisher wrote data to item
   *
   * @param last_index_: item index which has been wrote last
   */
  inline void set_last_index(int32_t last_index) {
    // boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
    //    lock(mutex_);
    last_index_.store(last_index);
  }

  /**
   * \brief Get last_index__, when publisher or subscriber needs
   *
   * Return item index which has been wrote last
   */
  inline int32_t get_last_index() {
    // boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
    //    lock(mutex_);

    return last_index_.load();
  }

 private:
  /**
   * \brief Reserve writable item according last_index_
   *
   * Return item index which is used to record writable item
   */
  int32_t reserve_writable_item(ShmRingBuffer& ring_buffer);

  /**
   * \brief Reserve readable item according item_index
   *
   * Return result for reserve readable item, true or false
   */
  bool reserve_readable_item(ShmRingBuffer& ring_buffer, int32_t& item_index);

 private:
  // Mutex to protect access last_index__
  boost::interprocess::interprocess_mutex mutex_;
  // boost::interprocess::interprocess_condition last_index_cond_;
  std::atomic<int32_t> last_index_ = {kShmSegWroteNum};
  uint32_t queue_size_;

  bool get_next_readindex(int32_t& read_index);
};

}  // namespace shm_transport

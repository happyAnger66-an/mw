#include <sstream>
#include <glog/logging.h>

#include "mw_shm/shm_transport/shm_segment.h"

namespace shm_transport {
/**************************************************************************************
 * Public function in ShmSegment
 **************************************************************************************/
bool ShmSegment::InitItemsForWrite(
    boost::interprocess::managed_shared_memory*& segment, uint32_t msg_size,
    ShmRingBuffer& ring_buffer) {
  // Lock mutex in segment
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(mutex_);

  // Init descriptors_pub for all items
  uint64_t alloc_size =
      (uint64_t)((msg_size + kShmItemSize) * kShmItemSizeRatio);

  try {
    ring_buffer.items_desc = segment->find_or_construct<ShmItem>(
        "ItemDescriptor")[queue_size_](false, 0, msg_size, alloc_size);
  } catch (boost::interprocess::bad_alloc &e) {
    LOG(ERROR) << "Item allocate error";
    return false;
  }

  if (!ring_buffer.items_desc) {
    LOG(ERROR) << "Not create descriptors_items!";
    return false;
  }

  // Init all items
  auto desc = ring_buffer.items_desc;
  for (uint32_t i = 0; i < queue_size_; ++i) {
    std::stringstream item_name;
    item_name << i;

    uint8_t* addr = NULL;
    try {
      addr = segment->find_or_construct<uint8_t>(
          item_name.str().c_str())[alloc_size](0);
    } catch (boost::interprocess::bad_alloc &e) {
      LOG(ERROR) << "Addr item addr: " << i << " allocate error";
      return false;
    }

    LOG(INFO) << "item " << i << " data: " << desc->lock_num_.load();
    if (!addr) {
      LOG(ERROR) << "Not create " << i << " item!";
      return false;
    }

    ring_buffer.addrs.push_back(addr);
    std::stringstream ss;
    ss << "Write init shmItem " << i << " to index: " << i
       << " addr: " << (int64_t)addr;
    LOG(INFO) << ss.str();
  }

  return true;
}

bool ShmSegment::InitItemsForRead(
    boost::interprocess::managed_shared_memory*& shm_mgr,
    ShmRingBuffer& ring_buffer) {
  // Lock mutex in segment
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(mutex_);

  LOG(INFO) << "InitItemsForRead ";

  std::pair<ShmItem*, std::size_t> descriptors(nullptr, 0);
  descriptors = shm_mgr->find<ShmItem>("ItemDescriptor");
  ring_buffer.items_desc = descriptors.first;
  queue_size_ = descriptors.second;

  if (!ring_buffer.items_desc) {
    return false;
  }

  LOG(INFO) << "shm desc " << (int64_t)ring_buffer.items_desc;
  for (uint32_t i = 0; i < queue_size_; ++i) {
    std::stringstream item_name;
    item_name << i;

    uint8_t* addr = nullptr;
    try {
      addr = shm_mgr->find<uint8_t>(item_name.str().c_str()).first;
    } catch (boost::interprocess::bad_alloc &e) {
      LOG(ERROR) << "Find ShmItem " << i << " error";
      return false;
    }

    if (!addr) {
      LOG(ERROR) << "Not find " << i << " ShmItem!";
      return false;
    }

    ring_buffer.addrs.push_back(addr);
    std::stringstream ss;
    ss << "Connected ShmItem " << item_name.str() << " to index: " << i
       << " addr: " << (int64_t)addr;
    LOG(INFO) << ss.str();
  }

  return true;
}

bool ShmSegment::WriteData(const uint8_t* msg, uint32_t msg_len,
                           ShmRingBuffer& ring_buffer) {
  // LOG(INFO) << "Write radical start!";
  int32_t item_index;

  {
    // Lock mutex_ in segment
    // LOG(INFO) << "ShmSegment WriteData Lock";
    // boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
    //   segment_lock(mutex_);

    // Reserve next writable item
    item_index = reserve_writable_item(ring_buffer);

    // Block needs to be reallocated
    if (item_index == kShmSegWroteNum) {
      last_index_ = item_index;
      return false;
    }
  }

  // Get descriptor current pointer
  ShmItem* descriptors_curr = ring_buffer.items_desc + item_index;

  // LOG(INFO) << "ShmSegment WriteData item: [ " << item_index << " ] begin";
  // Write to item
  bool result = descriptors_curr->write_to_item(msg, msg_len,
                                                ring_buffer.addrs[item_index]);

  // Release reserve item, after we have wrote to item
  descriptors_curr->write_unlock();

  // Check write result, if failed, return; if succeed, continue
  if (!result) {
    LOG(ERROR) << "ShmSegment WriteData item: [ " << item_index << " ] failed!";
    return false;
  }

  // Set last_index_ to current
  set_last_index(item_index);

  // Publisher wrote done, notify subscriber read
  // last_index_cond_.notify_all();

  // LOG(INFO) << "ShmSegment WriteData item:[ " << item_index << " ] "
  //         << "ok!";
  return true;
}

/**************************************************************************************
 * Private function in ShmSegment
 * caller must hold mutex_
 **************************************************************************************/

/* caller must hold mutex_*/
int32_t ShmSegment::reserve_writable_item(ShmRingBuffer& ring_buffer) {
  // Get current last_index_
  int32_t write_curr = last_index_.load();

  /* First publish
  if (write_curr == -1) {
    ++write_curr;
    return write_curr;
  }*/

  auto desc_write_item = ring_buffer.items_desc;
  // Non-First publish
  int try_write_times = 0;
  while (write_curr != kShmSegWroteNum) {
    ++write_curr;

    // Find in cycle
    if (write_curr >= (int32_t)queue_size_) {
      write_curr = write_curr % queue_size_;
    }

    try_write_times++;
    if ((desc_write_item + write_curr)->try_write_lock()) {
      // LOG(INFO) << "Reserve write item " << write_curr << " succeed";
      return write_curr;
    } else {
      // LOG(INFO) << "Reserve write item " << write_curr << " failed";
    }

    /*if (try_write_times > 100) {
      return kShmSegWroteNum;
    }*/
  }

  // ROS in not ok
  return write_curr;
}

bool ShmSegment::reserve_readable_item(ShmRingBuffer& ring_buffer,
                                       int32_t& item_index) {
  if ((ring_buffer.items_desc + item_index)->try_read_lock()) {
    // LOG(INFO) << "Reserve read item [ " << item_index << " ] succeed";
    return true;
  } else {
    // LOG(INFO) << "Reserve read item [ " << item_index << " ] failed";
    item_index = -1;
    return false;
  }
}

}  // namespace shm_transport

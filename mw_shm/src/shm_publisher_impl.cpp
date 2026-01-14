#include "mw_shm/shm_transport/shm_publisher_impl.h"

#include "ros/ros.h"
#include "ros/service.h"

namespace shm_transport {

ShmPublisherImpl::ShmPublisherImpl() : segment_(nullptr), addr_pub_(nullptr) {}

ShmPublisherImpl::~ShmPublisherImpl() {
  // This just disconnect from the segment, any subscriber can still finish
  // reading it
  fini();
}

void ShmPublisherImpl::fini() {
  if (segment_) {
    delete segment_;
    segment_ = nullptr
  }

  if (addr_pub_) {
    delete[] addr_pub_;
    addr_pub_ = nullptr;
  }
}

bool ShmPublisherImpl::create_topic_segement(
    const std::string& topic, int32_t& index, uint32_t queue_size,
    uint64_t msg_size, uint64_t& real_alloc_size, std::string datatype,
    std::string md5sum, std::string msg_def) {
  // Get segment size
  uint64_t segment_size =
      kShmItemSizeRatio * queue_size * (msg_size + kShmItemSize) + kShmSegSize;

  if (topic.length() >= kShmUtilSegNameSize) {
    LOG(ERROR) << "Topic name length overflow";
    return false;
  }

  LOG(DEBUG) << "segment_size " << segment_size << " queue_size " << queue_size
             << " msg_size " << msg_size;

  ShmUtil shm_util;

  // Create segment
  segment_ = shm_util.create_segment(topic.c_str(), segment_size);

  // Create segment mgr
  segment_mgr_ = shm_util.createsegment__mgr(segment_);
  LOG(DEBUG) << "Created segment " << segment_ << " segment mgr "
             << segment_mgr_;

  // Init all blocks from publisher
  addr_pub_ = new uint8_t*[queue_size];

  if (!segment_ || !segment_mgr_ || !addr_pub_) {
    LOG(ERROR) << "Connected to SHM failed";
    index = -1;
    fini();
    return false;
  }

  try {
    shm_util.set_datatype(segment_, datatype);
    shm_util.set_md5sum(segment_, md5sum);
    shm_util.set_msg_def(segment_, msg_def);
  } catch (boost::interprocess::interprocess_exception& e) {
    LOG(ERROR) << "SHM save field failed";
  }

  return segment__mgr->init_all_blocks(*segment_, queue_size, msg_size,
                                       real_alloc_size, descriptors_pub_,
                                       addr_pub_);
}

}  // namespace shm_transport

#include "mw_shm/shm_transport/shm_util.h"
#include <algorithm>
#include <sstream>

namespace shm_transport {

namespace shm_util {

ShmGlobal::ShmGlobal() {}

/**************************************************************************************
 * Public function in ShmUtil
 **************************************************************************************/
std::shared_ptr<ShmMgr> OpenShm(const std::string& topic_name,
                                ShmRingBuffer& ring_buffer, std::string& md5sum,
                                std::string& datatype, std::string& msg_def) {
  std::string segment_name(topic_name);
  replace(segment_name.begin(), segment_name.end(), '/', ':');

  LOG(INFO) << "Open shm " << segment_name;

  boost::interprocess::managed_shared_memory* shm_mgr = nullptr;

  try {
    shm_mgr = new boost::interprocess::managed_shared_memory(
        boost::interprocess::open_only, segment_name.c_str());
  } catch (boost::interprocess::interprocess_exception& e) {
    LOG(WARNING) << "Open shm " << segment_name
                 << " only failed !!! reason: " << e.what();
    return nullptr;
  }

  if (!shm_mgr) {
    LOG(WARNING) << "Open shm " << segment_name << " is nullptr !!!";
    return nullptr;
  }

  ShmSegment* shm_segment = (shm_mgr->find<ShmSegment>("Segment")).first;

  LOG(INFO) << "Find shm_segment " << shm_segment;
  if (!shm_segment || !shm_segment->InitItemsForRead(shm_mgr, ring_buffer)) {
    delete shm_mgr;
    return nullptr;
  }

  md5sum = get_md5sum(shm_mgr);
  datatype = get_datatype(shm_mgr);
  msg_def = get_msg_def(shm_mgr);

  if (md5sum == "" || datatype == "" || msg_def == "") {
    LOG(INFO) << "Find msg info failed!!! md5sum: " << md5sum.c_str()
              << " datatype: " << datatype.c_str()
              << " msg_def: " << msg_def.c_str();
    delete shm_mgr;
    return nullptr;
  }
  return std::make_shared<ShmMgr>(shm_mgr, shm_segment);
}

ShmSegment* create_segment(boost::interprocess::managed_shared_memory* shm_mgr,
                           uint32_t queue_size) {
  LOG(INFO) << "Create shm segment";

  ShmSegment* segment =
      shm_mgr->find_or_construct<ShmSegment>("Segment")(queue_size);

  if (!segment) {
    LOG(ERROR) << "Segment is nullptr";
    return segment;
  }

  LOG(INFO) << "Create shm segment success: " << segment;
  return segment;
}

std::shared_ptr<ShmMgr> CreateShm(const std::string& topic_name,
                                  uint32_t msg_size, uint32_t queue_size,
                                  ShmRingBuffer& ring_buffer,
                                  const std::string& md5sum,
                                  const std::string& datatype,
                                  const std::string& msg_def) {
  std::string segment_name(topic_name);
  replace(segment_name.begin(), segment_name.end(), '/', ':');

  LOG(INFO) << "Create shm " << segment_name.c_str();

  boost::interprocess::managed_shared_memory* shm_mgr = nullptr;
  uint64_t segment_size = static_cast<uint64_t>(
      kShmItemSizeRatio * queue_size * (msg_size + kShmItemSize) + kShmSegSize);

  try {
    shm_mgr = new boost::interprocess::managed_shared_memory(
        boost::interprocess::open_or_create, segment_name.c_str(),
        segment_size);
  } catch (boost::interprocess::interprocess_exception& e) {
    LOG(ERROR) << "Create segment failed topic: " << topic_name
               << "reason: " << e.what();
    return nullptr;
  }

  ShmSegment* shm_segment = create_segment(shm_mgr, queue_size);
  if (!shm_segment ||
      !shm_segment->InitItemsForWrite(shm_mgr, msg_size, ring_buffer)) {
    delete shm_mgr;
    return nullptr;
  }

  set_md5sum(shm_mgr, md5sum);
  set_datatype(shm_mgr, datatype);
  set_msg_def(shm_mgr, msg_def);
  return std::make_shared<ShmMgr>(shm_mgr, shm_segment);
}

bool RemoveShm(const std::string& topic_name) {
  LOG(INFO) << "Remove shm " << topic_name;

  std::string segment_name(topic_name);
  replace(segment_name.begin(), segment_name.end(), '/', ':');

  bool status = false;

  try {
    status =
        boost::interprocess::shared_memory_object::remove(segment_name.c_str());
  } catch (boost::interprocess::interprocess_exception &e) {
    LOG(ERROR) << "Delete shm failed topic: " << topic_name
               << " what:" << e.what();
  }

  return status;
}

bool EndWith(const std::string& str, const std::string& suffix) {
  if (str.size() < suffix.size()) {
    return false;
  }

  std::string estr = str.substr(str.size() - suffix.size());
  return estr == suffix;
}

void SetSegmentString(boost::interprocess::managed_shared_memory*& segment,
                      std::string string_name, std::string string_content) {
  segment->find_or_construct<SHMString>(string_name.c_str())(
      string_content.c_str(), segment->get_segment_manager());
}

std::string GetSegmentString(
    boost::interprocess::managed_shared_memory*& segment,
    std::string string_name) {
  std::pair<SHMString*, size_t> p =
      segment->find<SHMString>(string_name.c_str());
  if (!p.first) {
    return std::string("");
  }
  return p.first->c_str();
}
/**************************************************************************************
 * Private function in shm_util
 **************************************************************************************/
void set_segment_string(boost::interprocess::managed_shared_memory*& segment,
                        std::string string_name, std::string string_content) {
  segment->find_or_construct<SHMString>(string_name.c_str())(
      string_content.c_str(), segment->get_segment_manager());
  LOG(INFO) << "set string: " << string_name.c_str() << " "
            << string_content.c_str();
}

std::string get_segment_string(
    boost::interprocess::managed_shared_memory*& segment,
    std::string string_name) {
  std::pair<SHMString*, size_t> p =
      segment->find<SHMString>(string_name.c_str());
  LOG(INFO) << "get string: " << string_name.c_str() << " " << p.first;
  if (!p.first) {
    return std::string("");
  }
  return p.first->c_str();
}

void set_datatype(boost::interprocess::managed_shared_memory*& segment,
                  std::string content) {
  set_segment_string(segment, "datatype", content);
}

std::string get_datatype(boost::interprocess::managed_shared_memory*& segment) {
  return get_segment_string(segment, "datatype");
}

void set_md5sum(boost::interprocess::managed_shared_memory*& segment,
                std::string content) {
  set_segment_string(segment, "md5sum", content);
}

std::string get_md5sum(boost::interprocess::managed_shared_memory*& segment) {
  return get_segment_string(segment, "md5sum");
}

void set_msg_def(boost::interprocess::managed_shared_memory*& segment,
                 std::string content) {
  set_segment_string(segment, "msg_def", content);
}

std::string get_msg_def(boost::interprocess::managed_shared_memory*& segment) {
  return get_segment_string(segment, "msg_def");
}

}  // namespace shm_util
}  // namespace shm_transport

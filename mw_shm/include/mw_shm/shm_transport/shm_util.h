#pragma once

#include <sys/types.h>
#include <unistd.h>

#include <mutex>
#include <string>
#include <unordered_map>

#include "mw_shm/shm_transport/shm_ringbuffer.h"
#include "mw_shm/shm_transport/shm_segment.h"

namespace shm_transport {

typedef boost::interprocess::allocator<
    char, boost::interprocess::managed_shared_memory::segment_manager>
    CharAllocator;
typedef boost::interprocess::basic_string<char, std::char_traits<char>,
                                          CharAllocator>
    SHMString;

/**
 * \brief Class for SharedMemoryUtil, defines some util functions of shared
 memory.

 * 1) create segment, get segment
 * 2) create segment mgr, get segment mgr
 * 3) get block descriptors
 * 4) remove segment
 */
namespace shm_util {

#define DISALLOW_COPY_AND_ASSIGN(TypeName) \
  TypeName(const TypeName&) = delete;      \
  TypeName& operator=(const TypeName&) = delete

#define DISALLOW_IMPLICIT_CONSTRUCTORS(classname) \
 private:                                         \
  classname();                                    \
  DISALLOW_COPY_AND_ASSIGN(classname);

#define DECLARE_SINGLETON(classname)        \
 public:                                    \
  static classname* instance() {            \
    static classname instance;              \
    return &instance;                       \
  }                                         \
  DISALLOW_IMPLICIT_CONSTRUCTORS(classname) \
 private:

using shm_transport::ShmSegment;

/**
 * \brief open ShmInstance pointer, according to topic name
 *
 * @param topic_name: topic name
 * Return segment pointer
 */
class ShmMgr {
 public:
  ShmMgr(boost::interprocess::managed_shared_memory* manager,
         ShmSegment* segment)
      : mgr(manager), shm_segment(segment) {}
  ~ShmMgr() {
    if (mgr) {
      delete mgr;
      mgr = nullptr;
    }
  }
  boost::interprocess::managed_shared_memory* mgr;
  ShmSegment* shm_segment;
};

class ShmGlobal {
 public:
  void AddShmOwner(const std::string& topic, pid_t pid) {
    const std::lock_guard<std::mutex> guard(lock_);
    shm_owners_[topic] = pid;
  }

  void RemoveShmOwner(const std::string& topic, pid_t pid) {
    (void)pid;
    const std::lock_guard<std::mutex> guard(lock_);
    shm_owners_.erase(topic);
  }

  pid_t GetShmOwner(const std::string& topic) {
    pid_t owner = -1;
    const std::lock_guard<std::mutex> guard(lock_);
    auto find = shm_owners_.find(topic);
    if (find != shm_owners_.end()) {
      owner = find->second;
    }

    return owner;
  }

 private:
  std::mutex lock_;
  std::unordered_map<std::string, pid_t> shm_owners_;

  DECLARE_SINGLETON(ShmGlobal)
};

std::shared_ptr<ShmMgr> OpenShm(const std::string& topic_name,
                                ShmRingBuffer& ring_buffer, std::string& md5sum,
                                std::string& datatype, std::string& msg_def);

/**
 * \brief create ShmInstance pointer, according to topic name
 *
 * @param topic_name: topic name
 * @param msg_size: msg size
 * @param queue_size: queue size
 * Return segment pointer
 */
std::shared_ptr<ShmMgr> CreateShm(const std::string& topic_name,
                                  uint32_t msg_size, uint32_t queue_size,
                                  ShmRingBuffer& ring_buffer,
                                  const std::string& md5sum,
                                  const std::string& datatype,
                                  const std::string& msg_def);

/**
 * \brief Remove segment, according to segment name
 *
 * @param topic_name: topic name
 * Return result for remove segment
 */
bool RemoveShm(const std::string& topic_name);

bool EndWith(const std::string& str, const std::string& suffix);

void SetSegmentString(boost::interprocess::managed_shared_memory*& segment,
                      std::string string_name, std::string string_content);

std::string GetSegmentString(
    boost::interprocess::managed_shared_memory*& segment,
    std::string string_name);

void set_datatype(boost::interprocess::managed_shared_memory*& segment,
                  std::string content);

std::string get_datatype(boost::interprocess::managed_shared_memory*& segment);

void set_md5sum(boost::interprocess::managed_shared_memory*& segment,
                std::string content);

std::string get_md5sum(boost::interprocess::managed_shared_memory*& segment);

void set_msg_def(boost::interprocess::managed_shared_memory*& segment,
                 std::string content);

std::string get_msg_def(boost::interprocess::managed_shared_memory*& segment);

}  // namespace shm_util

}  // namespace shm_transport
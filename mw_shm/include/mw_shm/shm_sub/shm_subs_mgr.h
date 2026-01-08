#pragma once

#include <pthread.h>

#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "shm_sub/shm_subscriber.h"

namespace shm_sub {
class ShmSubsMgr {
 public:
  static ShmSubsMgr& Instance() {
    pthread_once(&once_, ShmSubsMgr::init);
    return *shm_subs_mgr;
  }

  std::shared_ptr<ShmSubscriber> GetShmTopic(const std::string& topic_name) {
    std::lock_guard<std::mutex> lck(lock_);
    if (subs_map_.find(topic_name) == subs_map_.end()) {
      return nullptr;
    }
    return subs_map_[topic_name];
  }

  std::shared_ptr<ShmSubscriber> AddShmTopic(const std::string& topic_name) {
    std::lock_guard<std::mutex> lck(lock_);
    if (subs_map_.find(topic_name) == subs_map_.end()) {
      subs_map_[topic_name] = std::make_shared<ShmSubscriber>(topic_name);
    }

    return subs_map_[topic_name];
  }

 private:
  static pthread_once_t once_;
  static std::shared_ptr<ShmSubsMgr> shm_subs_mgr;
  std::map<std::string, std::shared_ptr<ShmSubscriber>> subs_map_;
  std::mutex lock_;
  static void init() { shm_subs_mgr = std::make_shared<ShmSubsMgr>(); }
};
}  // namespace shm_sub
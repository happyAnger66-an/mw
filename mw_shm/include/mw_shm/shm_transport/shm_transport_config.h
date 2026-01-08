#pragma once

#include <pthread.h>
#include <map>
#include <memory>
#include <string>

#include <boost/noncopyable.hpp>
#include <ros/ros.h>
#include "shm_protos/shm_transport_config.pb.h"

namespace shm_transport {
class ShmTransportConfig : boost::noncopyable {
 public:
  ~ShmTransportConfig() {}

  static ShmTransportConfig &Instance() {
    std::lock_guard<std::mutex> lock(cfg_lock);
    pthread_once(&once, &ShmTransportConfig::init);
    return *shm_transport_config;
  }

  bool IsShmTopic(const std::string &topic_name) {
    // std::lock_guard<std::mutex> lock(cfg_lock);
    if (shm_transport_config_map_.find(topic_name) !=
        shm_transport_config_map_.end()) {
      return true;
    }

    return false;
  }

 private:
  ShmTransportConfig();

  static void init() { shm_transport_config = new ShmTransportConfig; }
  static pthread_once_t once;
  static ShmTransportConfig *shm_transport_config;
  static std::mutex cfg_lock;
  std::map<std::string, mw::TopicConfig> shm_transport_config_map_;
};

}  // namespace shm_transport
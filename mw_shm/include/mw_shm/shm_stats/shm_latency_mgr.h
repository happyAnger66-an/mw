#pragma once

#include <pthread.h>
#include <mutex>
#include <map>

#include "shm_latency.h"

namespace shm_stats {

class ShmSubLatMgr {
 public:
  ShmSubLatMgr() {}
  static std::shared_ptr<ShmSubLatMgr> Instance() {
    pthread_once(&once, &ShmSubLatMgr::init);
    return lat_mgr;
  }

  int32_t AddLatency(const std::string &topic, const std::string &comm,
                     int64_t latency);
  shm_stats::LatStatus GetLatInfo(const std::string &topic,
                                  const std::string &comm,
                                  shm_stats::LatInfo &lat);
  shm_stats::LatStatus GetStatus(const std::string &topic,
                                 const std::string &comm);

 private:
  static void init() { lat_mgr = std::make_shared<ShmSubLatMgr>(); }
  static pthread_once_t once;
  static std::shared_ptr<ShmSubLatMgr> lat_mgr;
  std::mutex mutex_;
  std::map<std::string, std::shared_ptr<shm_stats::ShmLat>> sub_lat_;

  std::string get_shm_name(const std::string &comm, const std::string &topic);

 private:
};

}  // namespace shm_stats
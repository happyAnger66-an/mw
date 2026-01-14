#include <glog/logging.h>

#include "mw_shm/shm_stats/shm_latency_mgr.h"

namespace shm_stats {

pthread_once_t ShmSubLatMgr::once = PTHREAD_ONCE_INIT;
std::shared_ptr<ShmSubLatMgr> ShmSubLatMgr::lat_mgr = nullptr;

std::string ShmSubLatMgr::get_shm_name(const std::string &comm,
                                       const std::string &topic) {
  std::string shm_name = comm + ":" + topic + "_sublat_stats";
  replace(shm_name.begin(), shm_name.end(), '/', ':');
  return shm_name;
}

int32_t ShmSubLatMgr::AddLatency(const std::string &topic,
                                 const std::string &comm, int64_t latency) {
  if (latency < 0) {
    /*LOG(ERROR) << "latency is less than 0 " << topic << " comm:" << comm
               << std::endl;*/
    return -1;
  }

  std::string lat_stats_name = get_shm_name(comm, topic);
  std::shared_ptr<shm_stats::ShmLat> lat_stat = nullptr;

  {
    std::lock_guard<std::mutex> lk(mutex_);
    auto hz_iter = sub_lat_.find(lat_stats_name);
    if (hz_iter == sub_lat_.end()) {
      lat_stat = std::make_shared<shm_stats::ShmLat>(lat_stats_name,
                                                     shm_stats::ShmFlag::WRITE);
      if (lat_stat == nullptr || 0 != lat_stat->Open()) {
        LOG(WARNING) << "failed to create sub lat stats " << lat_stats_name
                     << "\n";
        return -1;
      }

      sub_lat_[lat_stats_name] = lat_stat;
    }
    lat_stat = sub_lat_[lat_stats_name];
  }
  lat_stat->AddSample(latency / 1000);

  return 0;
}

shm_stats::LatStatus ShmSubLatMgr::GetStatus(const std::string &comm,
                                             const std::string &topic) {
  shm_stats::LatInfo lat;
  shm_stats::LatStatus status;
  status = GetLatInfo(comm, topic, lat);
  if (status != shm_stats::LatStatus::NORMAL) {
    return status;
  }

  return shm_stats::LatStatus::NORMAL;
}

shm_stats::LatStatus ShmSubLatMgr::GetLatInfo(const std::string &comm,
                                              const std::string &topic,
                                              shm_stats::LatInfo &lat) {
  std::string lat_stats_name = get_shm_name(comm, topic);
  auto hz_iter = sub_lat_.find(lat_stats_name);
  std::shared_ptr<shm_stats::ShmLat> lat_stat = nullptr;
  if (hz_iter == sub_lat_.end()) {
    lat_stat = std::make_shared<shm_stats::ShmLat>(lat_stats_name,
                                                   shm_stats::ShmFlag::READ);
    if (0 != lat_stat->Open()) {
      // LOG(WARNING) << "failed to read sub lat stats " << lat_stats_name <<
      // "\n";
      return shm_stats::LatStatus::NOT_EXIST;
    }

    sub_lat_[lat_stats_name] = lat_stat;
  }

  shm_stats::LatStatus status = sub_lat_[lat_stats_name]->GetLatInfo(lat);
  if (status == shm_stats::LatStatus::TIMEOUT) { /* we may use a deleted shm,
                                                   reopen it next time.*/
    sub_lat_.erase(lat_stats_name);
  }

  if (status != shm_stats::LatStatus::NORMAL) {
    /*LOG(WARNING) << "read sub lat stats not normal" << lat_stats_name
                 << " status:" << static_cast<int>(status);*/
  }

  return status;
}

}  // namespace shm_stats
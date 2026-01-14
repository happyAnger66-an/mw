#include <glog/logging.h>
#include "mw_base/base_dir.h"

#include <ros/ros.h>
#include "proto_util/proto_io.h"
#include "mw_shm/shm_transport/shm_transport_config.h"

namespace shm_transport {

pthread_once_t ShmTransportConfig::once = PTHREAD_ONCE_INIT;
ShmTransportConfig* ShmTransportConfig::shm_transport_config = nullptr;
std::mutex ShmTransportConfig::cfg_lock;

ShmTransportConfig::ShmTransportConfig() {
  // get bring config
  std::string config_path = mw_base::GetBaseDirPath(mw_base::BaseDir::kConfigDir) +
                            "/config/default/onboard/shm_transport.pb.conf";
  mw::ShmTransportConfig shm_pb_config;
  if (!proto_util::ReadTextProtoFile(config_path, &shm_pb_config)) {
    LOG(WARNING) << "failed to load config: " << config_path;
  }

  for (const auto& topic_config : shm_pb_config.config()) {
    if (shm_transport_config_map_.find(topic_config.name()) !=
        shm_transport_config_map_.end()) {
      LOG(WARNING) << "topic: [ " << topic_config.name()
                   << " ] shm config already exist!!!";
      continue;
    }

    LOG(INFO) << "shm config topic: " << topic_config.name();
    shm_transport_config_map_[topic_config.name()] = topic_config;
  }
}

}  // namespace shm_transport
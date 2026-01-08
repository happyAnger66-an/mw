#pragma once

#include <string>

#include <boost/filesystem.hpp>

#include "mw_proto_util/proto_io.h"

#include "absl/strings/str_format.h"
#include "mw_base/base_dir.h"
#include "mw_common/robot_info.h"

namespace mw_common {

// Returns required ConfigType configurations based on input.
template <typename ConfigType>
const ConfigType CreateConfig(std::string config_type) {
  ConfigType config;

  const auto& base_dir = mw_base::GetBaseDirPath(mw_base::BaseDir::kConfigDir);
  std::string robot_name =
      mw_common::RobotInfoProvider::GetRobotInfo().name();
  auto config_file = absl::StrFormat("%s/config/robot/%s/%s.pb.conf",
                                     base_dir, robot_name, config_type);
  boost::system::error_code error;
  if (boost::filesystem::is_regular_file(config_file, error) &&
      mw_proto_util::ReadTextProtoFile(config_file, &config)) {
    LOG(INFO) << config_type << "using " << config_file;
  } else {
    auto default_filepath =
        absl::StrFormat("%s/config/default/%s.pb.conf", base_dir, config_type);
    LOG(INFO) << config_type << "using " << default_filepath;
    CHECK(mw_proto_util::ReadTextProtoFile(default_filepath, &config));
  }

  return config;
}

// Gets hardware config from parameter server.
//const onboard_config::HardwareConfig& GetHardwareConfig();

}  // namespace mw_comm

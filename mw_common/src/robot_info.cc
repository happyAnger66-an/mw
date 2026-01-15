#include "mw_common/robot_info.h"

#include <absl/strings/match.h>
#include <absl/strings/str_split.h>
#include <glog/logging.h>

#include <fstream>
#include <iostream>
#include <string>

#include "mw_base/base_dir.h"
#include "mw_common_protos/robot_info.pb.h"

DEFINE_string(robot_name, "", "robot's name");

namespace mw_common {

const char kRobotNameFile[] = "/opt/anyverse/robot_info/name";

static bool is_like_vehname(const std::string& robot_name) {
  return absl::StartsWith(robot_name, "10") && robot_name.length() >= 5;
}

bool CheckVehName(const std::string& robot_name) {
  if (is_like_vehname(robot_name)) {
    auto vid = std::stoi(robot_name.substr(0, 5));
    if (vid > 10000 && vid < 20000) {
      return true;
    }
  }
  return false;
}

std::string PraserVehNameFromBags(std::string bags) {
  std::string robot_name;
  std::vector<std::string> bags_praser = absl::StrSplit(bags, ",");
  std::vector<std::string> bag_path_praser =
      absl::StrSplit(bags_praser[0], "/");
  auto bag_path_tail = bag_path_praser.rbegin();
  auto bag_name = *bag_path_tail;
  std::vector<std::string> bag_name_praser = absl::StrSplit(bag_name, ".");
  std::vector<std::string> bag_prefix_praser =
      absl::StrSplit(bag_name_praser[0], "_");
  for (const auto& str : bag_prefix_praser) {
    if (CheckVehName(str)) {
      LOG(INFO) << "praser robot_name from local bag : " << str;
      robot_name = str;
      break;
    }
  }
  if (robot_name.empty()) {
    const auto bag_dir_iter = ++bag_path_tail;
    if (bag_dir_iter == bag_path_praser.rend()) {
      return robot_name;
    }

    std::vector<std::string> bag_dir_praser =
        absl::StrSplit(*(bag_dir_iter), "_");
    for (const auto& str : bag_dir_praser) {
      if (CheckVehName(str)) {
        LOG(INFO) << "praser robot_name from local bag dir : " << str;
        robot_name = str;
        break;
      }
    }
  }
  return robot_name;
}

std::string PraserVehNameFromTrip(std::string trip) {
  std::string robot_name;
  std::vector<std::string> trip_praser = absl::StrSplit(trip, "_");
  auto str = *trip_praser.rbegin();
  if (CheckVehName(str)) {
    LOG(INFO) << "praser robot_name from trip : " << str;
    robot_name = str;
  }
  return robot_name;
}

bool RobotInfoProvider::is_init_ = false;
RobotInfo RobotInfoProvider::robot_info_;
// static
const RobotInfo& RobotInfoProvider::GetRobotInfo() {
  if (!is_init_) {
    Init();
  }

  return robot_info_;
}

void RobotInfoProvider::SetRobotName(std::string robot_name) {
  if (!is_init_) {
    is_init_ = true;
  }

  robot_info_.set_name(robot_name);
  std::string type = "X6000";
  if (is_like_vehname(robot_name)) {
    auto vid = std::stoi(robot_name.substr(0, 5));
    if (vid <= 10014 && vid != 10010) {
      type = "FAW_J7";
    }
  }
  robot_info_.set_type(type);
}

void RobotInfoProvider::Init() {
  std::string data;

  if (FLAGS_robot_name.empty()) {
    std::ifstream infile;
    infile.open(kRobotNameFile, std::ios::in);
    infile >> data;
    infile.close();
    if (data == "") {
      LOG(FATAL) << "Can't find robot name in " << kRobotNameFile;
    }
  } else {
    data = FLAGS_robot_name;
    LOG(INFO) << "robot_name using setting value:" << data;
  }

  SetRobotName(data);
}

}  // namespace mw_common

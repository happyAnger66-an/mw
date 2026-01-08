#pragma once

#include <string>

#include <gflags/gflags.h>

#include "mw_common_protos/robot_info.pb.h"

#include "mw_base/macros.h"

namespace mw_common {

using RobotInfo = mw::common::RobotInfo;

bool CheckVehName(const std::string& robot_name);
std::string PraserVehNameFromBags(std::string bags);
std::string PraserVehNameFromTrip(std::string trip);
// CarId class provides basic functionality of a car id. Use static method
// to instantiate CarId to make sure all the instances are valid.
class RobotInfoProvider {
 public:
  static void Init();

  static const RobotInfo& GetRobotInfo();

  static void SetRobotName(std::string robot_name);

 private:
  static bool is_init_;
  //  static std::string vin_;
  static RobotInfo robot_info_;

  DECLARE_SINGLETON(RobotInfoProvider)
};

}  // namespace mw

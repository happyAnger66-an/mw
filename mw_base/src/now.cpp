#include "mw_base/now.h"

// #include <ros/time.h>
#include <chrono>  // NOLINT
#include <rclcpp/clock.hpp>
#include <rclcpp/time.hpp>

namespace mw_base {
namespace {

NowNsImplFunction g_now_ns_impl = &SimTimeNowNs;

}  // namespace

int64_t NowNs() { return g_now_ns_impl(); }

void OverrideNowNsImpl(NowNsImplFunction now_ns_impl) {
  g_now_ns_impl = now_ns_impl;
}

int64_t WallClockNowNs() {
  return std::chrono::time_point_cast<
             std::chrono::duration<int64_t, std::nano>>(
             std::chrono::system_clock::now())
      .time_since_epoch()
      .count();
}

int64_t SteadyClockNowNs() {
  return std::chrono::time_point_cast<
             std::chrono::duration<int64_t, std::nano>>(
             std::chrono::steady_clock::now())
      .time_since_epoch()
      .count();
}

int64_t SimTimeNowNs() {
  rclcpp::Clock ros_clock(RCL_ROS_TIME);
  rclcpp::Time ros_now = ros_clock.now();
  return static_cast<int64_t>(ros_now.nanoseconds());
}

}  // namespace mw_base

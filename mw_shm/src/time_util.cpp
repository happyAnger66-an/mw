#include "mw_shm/time_util.h"

namespace shm_stats {

int64_t NowNs() {
  return std::chrono::time_point_cast<
             std::chrono::duration<int64_t, std::nano>>(
             std::chrono::system_clock::now())
      .time_since_epoch()
      .count();
}

int64_t NowNsSteady() {
  return std::chrono::time_point_cast<
             std::chrono::duration<int64_t, std::nano>>(
             std::chrono::steady_clock::now())
      .time_since_epoch()
      .count();
}

}  
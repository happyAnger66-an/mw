#include <algorithm>

#include "mw_shm/shm_stats/shm_names.h"

namespace shm_stats {

std::string GetTypeString(int type) {
  switch (type) {
    case 0:
      return "pub";
    case 1:
      return "sub";
    default:
      return "unkown";
  }
}

std::string GetShmCntNames(const std::string &node_name,
                           const std::string &topic, int type) {
  std::string shm_name(node_name + "_" + topic + "_" + GetTypeString(type) +
                       "_record");
  replace(shm_name.begin(), shm_name.end(), '/', ':');
  return shm_name;
}

std::string GetShmThreadsNames(const std::string &node_name) {
  std::string shm_name(node_name + "_threads");
  replace(shm_name.begin(), shm_name.end(), '/', ':');
  return shm_name;
}

}  // namespace shm_stats

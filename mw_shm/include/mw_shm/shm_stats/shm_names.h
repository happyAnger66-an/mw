#pragma once

#include <string>

namespace shm_stats {

std::string GetTypeString(int type);

std::string GetShmCntNames(const std::string &node_name,
                           const std::string &topic, int type);

std::string GetShmThreadsNames(const std::string &node_name);

}  // namespace shm_stats

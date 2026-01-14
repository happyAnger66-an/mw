#pragma once
#include <vector>
#include "mw_shm/shm_transport/shm_item.h"

namespace shm_transport {
struct ShmRingBuffer {
  ShmItem *items_desc;
  std::vector<uint8_t *> addrs;
};

}  // namespace shm_transport
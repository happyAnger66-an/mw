
#include <pthread.h>

#include <map>
#include <memory>
#include <string>
#include "shm_sub/shm_subs_mgr.h"

namespace shm_sub {
pthread_once_t ShmSubsMgr::once_ = PTHREAD_ONCE_INIT;
std::shared_ptr<ShmSubsMgr> ShmSubsMgr::shm_subs_mgr = nullptr;
}  // namespace shm_sub
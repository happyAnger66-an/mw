#include <fstream>
#include <boost/filesystem.hpp>
#include <boost/interprocess/sync/file_lock.hpp>
#include <boost/interprocess/sync/scoped_lock.hpp>
#include <glog/logging.h>

#include "mw_shm/shm_probe/shm_probe.h"
#include "mw_shm/time_util.h"
namespace mw {
namespace shm_probe {

pthread_once_t ShmStastics::once = PTHREAD_ONCE_INIT;
std::shared_ptr<ShmStastics> ShmStastics::shm_stastics = nullptr;

int ShmSegmentStats::AddTransport(int64_t uuid, int pid, int flag) {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(*mutex_);

  if (all_connections_->find(uuid) != all_connections_->end()) {
    return -1;
  } else {
    transport ts{};
    ts.uuid = uuid;
    ts.pid = pid;
    ts.flag = flag;
    all_connections_->insert(std::pair<int64_t, transport>(uuid, ts));
  }
  return 0;
}

int ShmSegmentStats::DelTransport(int64_t uuid) {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(*mutex_);

  return all_connections_->erase(uuid);
}

int ShmSegmentStats::AddWriteBytes(int64_t uuid, int32_t bytes) {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(*mutex_);

  auto iter = all_connections_->find(uuid);
  if (iter == all_connections_->end()) {
    return -1;
  }

  transport &ts = iter->second;
  ts.write_bytes += bytes;
  ts.write_msgs++;
  ts.last_write_timestamp = shm_stats::NowNsSteady();

  return 0;
}

int ShmSegmentStats::AddReadBytes(int64_t uuid, int32_t bytes) {
  boost::interprocess::scoped_lock<boost::interprocess::interprocess_mutex>
      lock(*mutex_);

  auto iter = all_connections_->find(uuid);
  if (iter == all_connections_->end()) {
    return -1;
  }

  transport &ts = iter->second;
  ts.read_bytes += bytes;
  ts.read_msgs++;
  ts.last_read_timestamp = shm_stats::NowNsSteady();

  return 0;
}

int ShmSegmentStats::open_for_read() {
  std::string shm_name = topic_ + "_shm_stats";
  replace(shm_name.begin(), shm_name.end(), '/', ':');

  try {
    shm_mgr_ = new boost::interprocess::managed_shared_memory(
        boost::interprocess::open_only, shm_name.c_str());
  } catch (boost::interprocess::interprocess_exception &e) {
    LOG(WARNING) << "Open shm seg stats:" << shm_name.c_str()
                 << " only failed !!!";
    return -1;
  }

  std::stringstream ss;
  ss << shm_name << "_map";
  LOG(INFO) << "Open shm seg stats map" << ss.str().c_str();
  all_connections_ = shm_mgr_->find<ShmMap>(ss.str().c_str()).first;
  LOG(INFO) << "Open shm seg stats map result:" << all_connections_;

  if (!all_connections_) {
    LOG(WARNING) << "Open shm seg stats map nullptr: " << all_connections_;
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    return -1;
  }

  ss << "_mutex";
  mutex_ =
      shm_mgr_->find<boost::interprocess::interprocess_mutex>(ss.str().c_str())
          .first;
  if (!mutex_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    return -1;
  }

  return 0;
}

int ShmSegmentStats::open_for_write() {
  std::string seg_stats_name = topic_ + "_shm_stats";
  replace(seg_stats_name.begin(), seg_stats_name.end(), '/', ':');

  try {
    shm_mgr_ = new boost::interprocess::managed_shared_memory(
        boost::interprocess::open_or_create, seg_stats_name.c_str(), 65536);
  } catch (boost::interprocess::interprocess_exception &e) {
    LOG(WARNING) << "Create seg stats shm " << seg_stats_name.c_str()
                 << " failed !!!";
    return -1;
  }

  std::stringstream ss;
  ss << seg_stats_name << "_map";
  LOG(INFO) << "Create shm seg stats map" << ss.str().c_str();
  const ShmMapAllocator alloc_inst(shm_mgr_->get_segment_manager());
  all_connections_ =
      shm_mgr_->find_or_construct<ShmMap>(ss.str().c_str())(alloc_inst);
  LOG(INFO) << "Create seg stats shm map result" << all_connections_;

  if (!all_connections_) {
    LOG(WARNING) << "Create seg stats shm map nullptr: " << all_connections_;
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    return -1;
  }

  ss << "_mutex";
  mutex_ = shm_mgr_->find_or_construct<boost::interprocess::interprocess_mutex>(
      ss.str().c_str())();
  if (!mutex_) {
    delete shm_mgr_;
    shm_mgr_ = nullptr;
    return -1;
  }

  return 0;
}

std::vector<shm_probe::ShmSegmentStats::transport>
ShmSegmentStats::GetAllTransports() {
  std::vector<shm_probe::ShmSegmentStats::transport> all_connections;
  for (auto iter = all_connections_->begin(); iter != all_connections_->end();
       iter++) {
    all_connections.push_back(iter->second);
  }

  return all_connections;
}

int ShmSegmentStats::Open(int flag) {
  flag_ = flag;

  replace(topic_.begin(), topic_.end(), '/', ':');
  std::string file_lock("/var/run/" + topic_ + ".lock");
  std::fstream output_fstream(file_lock, std::fstream::out);
  boost::interprocess::file_lock f_lock(file_lock.c_str());

  {
    boost::interprocess::scoped_lock<boost::interprocess::file_lock> e_lock(
        f_lock);
    if (flag == 1) {
      return open_for_write();
    }

    return open_for_read();
  }
}

int ShmSegmentStats::Close() { return 0; }

std::shared_ptr<ShmSegmentStats> ShmStastics::find_seg_stats(
    const std::string &topic) {
  std::shared_ptr<ShmSegmentStats> shm_stat = nullptr;

  std::lock_guard<std::mutex> guard(mutex_);
  auto iter = all_seg_stats_.find(topic);
  if (iter == all_seg_stats_.end()) {
    shm_stat = std::make_shared<ShmSegmentStats>(topic);
    if (0 != shm_stat->Open(1)) {
      return nullptr;
    }
    all_seg_stats_[topic] = shm_stat;
  } else {
    shm_stat = iter->second;
  }

  return shm_stat;
}

int ShmStastics::StatOpen(const std::string &topic, int64_t uuid, int pid,
                          int flag) {
  std::shared_ptr<ShmSegmentStats> shm_stat = find_seg_stats(topic);
  if (!shm_stat) {
    return -1;
  }

  return shm_stat->AddTransport(uuid, pid, flag);
}

int ShmStastics::StatWrite(const std::string &topic, int64_t uuid, int bytes) {
  std::shared_ptr<ShmSegmentStats> shm_stat = find_seg_stats(topic);
  if (!shm_stat) {
    return -1;
  }

  return shm_stat->AddWriteBytes(uuid, bytes);
}

int ShmStastics::StatRead(const std::string &topic, int64_t uuid, int bytes) {
  std::shared_ptr<ShmSegmentStats> shm_stat = find_seg_stats(topic);
  if (!shm_stat) {
    return -1;
  }

  return shm_stat->AddReadBytes(uuid, bytes);
}

int ShmStastics::StatClose(const std::string &topic, int64_t uuid, int flag) {
  (void)flag;
  auto iter = all_seg_stats_.find(topic);
  std::shared_ptr<ShmSegmentStats> shm_stat;
  if (iter == all_seg_stats_.end()) {
    return -1;
  }

  shm_stat = iter->second;
  return shm_stat->DelTransport(uuid);
}

}  // namespace shm_probe
}  // namespace mw
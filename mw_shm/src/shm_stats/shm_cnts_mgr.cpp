#include <dirent.h>
#include <sys/types.h>

#include <glog/logging.h>

#include "mw_shm/time_util.h"
#include "mw_shm/shm_stats/shm_cnts_mgr.h"
#include "mw_shm/shm_stats/shm_names.h"

namespace shm_stats {

pthread_once_t ShmCntsMgr::once = PTHREAD_ONCE_INIT;
std::shared_ptr<ShmCntsMgr> ShmCntsMgr::cnts_mgr = nullptr;

bool ShmCntsMgr::endsWith(const std::string &str, const std::string &suffix) {
  if (str.size() < suffix.size()) {
    return false;
  }

  std::string estr = str.substr(str.size() - suffix.size());
  return estr == suffix;
}

int ShmCntsMgr::GetAllCntsRecords(ShmCntsMgr::CntsRecordVec &vec) {
  DIR *shm_dir = opendir("/dev/shm");
  if (shm_dir == NULL) {
    return -1;
  }

  struct dirent *entry;
  std::string suffix("_record");
  while ((entry = readdir(shm_dir)) != NULL) {
    std::string shm_name(entry->d_name);

    if (shm_name == "." || shm_name == "..") {
      continue;
    }

    if (!endsWith(shm_name, suffix)) {
      continue;
    }

    vec.push_back(shm_name);
  }

  closedir(shm_dir);
  return 0;
}

int32_t ShmCntsMgr::AddPubRecord(const std::string &shm_name,
                                 const std::string &node,
                                 const std::string &topic,
                                 const RecordTime &record) {
  std::shared_ptr<shm_stats::ShmCnts> pub_cnt = nullptr;
  std::lock_guard<std::mutex> lk(pub_mutex_);
  auto pub_iter = pub_cnts_.find(shm_name);
  if (pub_iter == pub_cnts_.end()) {
    pub_cnt = std::make_shared<shm_stats::ShmCnts>(node, topic, shm_name, 0,
                                                   shm_stats::ShmFlag::WRITE);
    if (pub_cnt == nullptr || 0 != pub_cnt->Open()) {
      LOG(WARNING) << "failed to create pub cnt " << shm_name << "\n";
      return -1;
    }

    pub_cnts_[shm_name] = pub_cnt;
  }

  pub_cnt = pub_cnts_[shm_name];
  pub_cnt->AddRecord(record);
  return 0;
}

int32_t ShmCntsMgr::AddSubRecord(const std::string &shm_name,
                                 const std::string &node,
                                 const std::string &topic,
                                 const RecordTime &record) {
  std::shared_ptr<shm_stats::ShmCnts> sub_cnt = nullptr;
  std::lock_guard<std::mutex> lk(sub_mutex_);
  auto sub_iter = sub_cnts_.find(shm_name);
  if (sub_iter == sub_cnts_.end()) {
    sub_cnt = std::make_shared<shm_stats::ShmCnts>(node, topic, shm_name, 1,
                                                   shm_stats::ShmFlag::WRITE);
    if (sub_cnt == nullptr || 0 != sub_cnt->Open()) {
      LOG(WARNING) << "failed to create sub cnt " << shm_name << "\n";
      return -1;
    }

    sub_cnts_[shm_name] = sub_cnt;
  }

  sub_cnt = sub_cnts_[shm_name];
  sub_cnt->AddRecord(record);
  return 0;
}

int32_t ShmCntsMgr::AddRecord(const std::string &node, const std::string &topic,
                              int type, const RecordTime &record) {
  std::string shm_name = GetShmCntNames(node, topic, type);

  if (type == 0) {
    AddPubRecord(shm_name, node, topic, record);
  } else {
    AddSubRecord(shm_name, node, topic, record);
  }

  return 0;
}

int ShmCntsMgr::GetPubRecord(const std::string &shm_name,
                             ShmCntRecord &record) {
  std::lock_guard<std::mutex> lk(pub_mutex_);
  auto pub_iter = pub_cnts_.find(shm_name);
  std::shared_ptr<shm_stats::ShmCnts> pub_shm_cnt = nullptr;
  if (pub_iter == pub_cnts_.end()) {
    pub_shm_cnt = std::make_shared<shm_stats::ShmCnts>(
        shm_name, shm_stats::ShmFlag::READ);
    if (0 != pub_shm_cnt->Open()) {
      // LOG(WARNING) << "failed to read sub lat stats " << lat_stats_name <<
      // "\n";
      return -1;
    }

    pub_cnts_[shm_name] = pub_shm_cnt;
  }

  pub_shm_cnt = pub_cnts_[shm_name];
  if (pub_shm_cnt) {
    record = pub_shm_cnt->GetRecord();
    if (record.update_time <= 0 ||
        (shm_stats::NowNsSteady() - record.update_time) / 1e9 > 10) {
      pub_cnts_.erase(shm_name);
      return -1;
    }
  }

  return 0;
}

int ShmCntsMgr::GetSubRecord(const std::string &shm_name,
                             ShmCntRecord &record) {
  std::lock_guard<std::mutex> lk(sub_mutex_);
  auto sub_iter = sub_cnts_.find(shm_name);
  std::shared_ptr<shm_stats::ShmCnts> sub_shm_cnt = nullptr;
  if (sub_iter == sub_cnts_.end()) {
    sub_shm_cnt = std::make_shared<shm_stats::ShmCnts>(
        shm_name, shm_stats::ShmFlag::READ);
    if (0 != sub_shm_cnt->Open()) {
      // LOG(WARNING) << "failed to read sub lat stats " << lat_stats_name <<
      // "\n";
      return -1;
    }

    sub_cnts_[shm_name] = sub_shm_cnt;
  }

  sub_shm_cnt = sub_cnts_[shm_name];
  if (sub_shm_cnt) {
    record = sub_shm_cnt->GetRecord();
    if (record.update_time <= 0 ||
        (shm_stats::NowNsSteady() - record.update_time) / 1e9 > 10) {
      sub_cnts_.erase(shm_name);
      return -1;
    }
  }
  return 0;
}

int ShmCntsMgr::GetRecord(const std::string &node, const std::string &topic,
                          int type, ShmCntRecord &record) {
  std::string shm_name = GetShmCntNames(node, topic, type);
  if (type == 0) {
    return GetPubRecord(shm_name, record);
  } else {
    return GetSubRecord(shm_name, record);
  }
}

int ShmCntsMgr::GetRecordInfo(const std::string &shm_name, std::string &node,
                              std::string &topic, int &type) {
  {
    std::lock_guard<std::mutex> lk(sub_mutex_);
    auto sub_iter = sub_cnts_.find(shm_name);
    if (sub_iter != sub_cnts_.end()) {
      topic = sub_iter->second->GetTopic();
      node = sub_iter->second->GetNode();
      type = sub_iter->second->GetType();
      return 0;
    }
  }

  {
    std::lock_guard<std::mutex> lk(pub_mutex_);
    auto pub_iter = pub_cnts_.find(shm_name);
    if (pub_iter != pub_cnts_.end()) {
      topic = pub_iter->second->GetTopic();
      node = pub_iter->second->GetNode();
      type = pub_iter->second->GetType();
      return 0;
    }
  }

  /* 从来没有打开过,说明不是本节点的pub/sub*/
  std::shared_ptr<shm_stats::ShmCnts> shm_cnt =
      std::make_shared<shm_stats::ShmCnts>(shm_name, shm_stats::ShmFlag::READ);

  if (!shm_cnt || 0 != shm_cnt->Open()) {
    return -1;
  }

  if (shm_cnt->GetType() == 0) {
    std::lock_guard<std::mutex> lk(pub_mutex_);
    pub_cnts_[shm_name] = shm_cnt;
  } else if (shm_cnt->GetType() == 1) {
    std::lock_guard<std::mutex> lk(sub_mutex_);
    sub_cnts_[shm_name] = shm_cnt;
  } else {
    return -1;
  }
  topic = shm_cnt->GetTopic();
  node = shm_cnt->GetNode();
  type = shm_cnt->GetType();

  return 0;
}

}  // namespace shm_stats

#pragma once

#include <pthread.h>
#include <mutex>

#include <string>
#include <utility>
#include <vector>

#include "shm_cnts.h"

namespace shm_stats {

class ShmCntsMgr {
 public:
  typedef std::vector<std::string> CntsRecordVec;
  ShmCntsMgr() {}
  static std::shared_ptr<ShmCntsMgr> Instance() {
    pthread_once(&once, &ShmCntsMgr::init);
    return cnts_mgr;
  }

  int32_t AddPubRecord(const std::string &shm_name, const std::string &node,
                       const std::string &topic, const RecordTime &record);
  int32_t AddSubRecord(const std::string &shm_name, const std::string &node,
                       const std::string &topic, const RecordTime &record);
  int32_t AddRecord(const std::string &node, const std::string &topic, int type,
                    const shm_stats::RecordTime &record);
  int GetPubRecord(const std::string &shm_name, ShmCntRecord &record);
  int GetSubRecord(const std::string &shm_name, ShmCntRecord &record);
  int GetRecord(const std::string &node, const std::string &topic, int type,
                ShmCntRecord &record);
  int GetRecordInfo(const std::string &shm_name, std::string &node,
                    std::string &topic, int &type);
  static int GetAllCntsRecords(CntsRecordVec &vec);

 private:
  static void init() { cnts_mgr = std::make_shared<ShmCntsMgr>(); }
  static pthread_once_t once;
  static std::shared_ptr<ShmCntsMgr> cnts_mgr;
  std::mutex pub_mutex_;
  std::mutex sub_mutex_;
  std::map<std::string, std::shared_ptr<shm_stats::ShmCnts>> pub_cnts_;
  std::map<std::string, std::shared_ptr<shm_stats::ShmCnts>> sub_cnts_;
  std::string get_shm_name(const std::string &node, const std::string &topic,
                           int type);
  static bool endsWith(const std::string &str, const std::string &suffix);
};

}  // namespace shm_stats
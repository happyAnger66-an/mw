#include <sys/types.h>
#include <unistd.h>

#include <fstream>
#include <boost/filesystem.hpp>
#include <boost/interprocess/sync/file_lock.hpp>

#include "shm_probe/shm_probe.h"
#include "mw_shm/shm_transport/shm_transport.h"

namespace shm_transport {

int32_t ShmTransport::read_lock_file(const std::string &name) {
  std::string file_name(name);
  replace(file_name.begin(), file_name.end(), '/', ':');
  std::string file_lock_name("/var/run/" + file_name + ".lock");
  if (!boost::filesystem::exists(file_lock_name)) {
    return -1;
  }

  flock_fd_ = open(file_lock_name.c_str(), O_WRONLY);
  if (flock_fd_ < 0) {
    LOG(INFO) << "Shm open flock failed: " << strerror(errno);
    return -1;
  }
  return 0;
}

int32_t ShmTransport::create_lock_file(const std::string &name) {
  std::string file_name(name);
  replace(file_name.begin(), file_name.end(), '/', ':');
  std::string file_lock_name("/tmp/" + file_name + ".lock");
  flock_fd_ = open(file_lock_name.c_str(), O_WRONLY | O_CREAT, 0644);

  if (flock_fd_ < 0) {
    LOG(INFO) << "Shm flock failed !!!" << file_lock_name
              << "reason: " << strerror(errno);
    return -1;
  }

  return 0;
}

bool ShmTransport::is_publisher_self(const std::string &name) {
  return shm_util::ShmGlobal::instance()->GetShmOwner(name) == getpid();
}

TsStatus ShmTransport::open_for_read(const std::string &md5sum,
                                     const std::string &datatype,
                                     const std::string &msg_def) {
  if (0 != create_lock_file(name_)) {
    return TsStatus::NOT_EXIST;
  }

  if (0 == lockf(flock_fd_, F_TLOCK, 0) && !is_publisher_self(name_)) {
    close(flock_fd_);
    flock_fd_ = -1;
    return TsStatus::NOT_EXIST;
  }

  shm_mgr_ =
      shm_util::OpenShm(name_, ring_buffer_, md5sum_, datatype_, msg_def_);
  if (!shm_mgr_) {
    return TsStatus::ERROR;
  }

  return TsStatus::READY;
}

TsStatus ShmTransport::open_for_write(const std::string &md5sum,
                                      const std::string &datatype,
                                      const std::string &msg_def) {
  if (msg_size_ == 0 || queue_size_ == 0) {
    return TsStatus::INVALID;
  }

  Close();  // Close last shm first.

  if (0 != create_lock_file(name_)) {
    return TsStatus::ERROR;
  }

  shm_mgr_ = shm_util::CreateShm(name_, msg_size_, queue_size_, ring_buffer_,
                                 md5sum, datatype, msg_def);
  md5sum_ = md5sum;
  datatype_ = datatype;
  msg_def_ = msg_def;

  if (!shm_mgr_) {
    return TsStatus::ERROR;
  }

  if (lockf(flock_fd_, F_LOCK, 0) != 0) {
    LOG(INFO) << "Shm flock failed !!!" << name_
              << "reason: " << strerror(errno);
    close(flock_fd_);
    flock_fd_ = -1;
    return TsStatus::ERROR;
  }

  shm_util::ShmGlobal::instance()->AddShmOwner(name_, getpid());
  return TsStatus::READY;
}

TsStatus ShmTransport::Open(const std::string &md5sum,
                            const std::string &datatype,
                            const std::string &msg_def) {
  TsStatus ret = TsStatus::UNKOWN;
  if (open_flag_ == OpenFlag::READ) {
    ret = open_for_read(md5sum, datatype, msg_def);
  } else if (open_flag_ == OpenFlag::WRITE) {
    ret = open_for_write(md5sum, datatype, msg_def);
  } else {
    return ret;
  }

  if (ret != TsStatus::READY) {
    return ret;
  }

  pid_t pid = getpid();
  mw::shm_probe::ShmStastics::Instance()->StatOpen(
      name_, uuid_, pid, static_cast<int>(open_flag_));
  return TsStatus::READY;
}

int32_t ShmTransport::Write(const uint8_t *data, uint32_t data_len) {
  bool ret = shm_mgr_->shm_segment->WriteData(data, data_len, ring_buffer_);
  if (ret) {
    mw::shm_probe::ShmStastics::Instance()->StatWrite(name_, uuid_,
                                                         data_len);
    return 0;
  }

  return -1;
}

int32_t ShmTransport::Read(ShmReadFunc read_func) {
  int32_t read_len = shm_mgr_->shm_segment->ReadData(
      read_func, last_read_index_, ring_buffer_);
  if (read_len > 0) {
    mw::shm_probe::ShmStastics::Instance()->StatRead(name_, uuid_, read_len);
  }
  return read_len;
}

void ShmTransport::Close() {
  mw::shm_probe::ShmStastics::Instance()->StatClose(
      name_, uuid_, static_cast<int>(open_flag_));

  if (shm_mgr_) {
    shm_mgr_.reset();
  }

  ring_buffer_.addrs.clear();
  ring_buffer_.items_desc = nullptr;

  if (flock_fd_ != -1) {
    close(flock_fd_);
    flock_fd_ = -1;
  }

  if (open_flag_ == OpenFlag::READ) {
    return;
  }

  shm_util::ShmGlobal::instance()->RemoveShmOwner(name_, getpid());
  bool status = shm_util::RemoveShm(name_);
  if (!status) {
    LOG(WARNING) << "Remove Shm: " << name_ << " failed !!!";
  }
}

}  // namespace shm_transport

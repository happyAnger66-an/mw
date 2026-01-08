#include "mw_base/base_dir.h"

#include <dirent.h>
#include <glog/logging.h>
#include <pwd.h>
#include <stdio.h>
#include <unistd.h>

#include <cassert>
#include <cstdlib>
#include <string>
#include <vector>

namespace mw_base {
namespace {
constexpr char kEnvNameConfigDir[] = "ANYVERSE_CONFIG_DIR";
constexpr char kEnvNameDataDir[] = "ANYVERSE_DATA_DIR";

// The maximum size needed for the user information buffer to be filled in by
// getpwnam_r() or getpwuid_r().
int GetUserInfoBufferSize() {
  const int bufsize = sysconf(_SC_GETPW_R_SIZE_MAX);
  if (bufsize == -1) {
    // Should be more than enough.
    // Ref: https://linux.die.net/man/3/getpwuid
    return 16384;
  } else {
    return bufsize;
  }
}
}  // namespace

// Returns value for environmental variable. Returns empty string if not found.
std::string GetEnv(const char* env_name) {
  CHECK(env_name) << "Invalid env name";
  const char* env_value = std::getenv(env_name);
  return env_value ? std::string(env_value) : std::string();
}

// Uses $HOME if available. Otherwise mines password entry (which includes home
// directory).
std::string GetHomeDir() {
  const std::string homedir = GetEnv("HOME");
  if (homedir.empty()) {
    static const int bufsize = GetUserInfoBufferSize();
    std::vector<char> buf(bufsize);
    struct passwd pwd;
    struct passwd* result;
    const int ret = getpwuid_r(getuid(), &pwd, buf.data(), bufsize, &result);
    CHECK(ret == 0 && result == &pwd) << "Failed to call getpwuid_r";
    return std::string(pwd.pw_dir);
  } else {
    return homedir;
  }
}

// Use $XDG_CACHE_HOME if available and fall back to $HOME/.cache otherwise.
std::string GetUserCacheHome() {
  std::string user_cache_home = GetEnv("XDG_CACHE_HOME");
  if (user_cache_home.empty()) {
    user_cache_home = GetHomeDir() + "/.cache";
  }
  return user_cache_home;
}

// Use $XDG_CONFIG_HOME if available and fall back to $HOME/.cache otherwise.
std::string GetUserConfigHome() {
  std::string user_config_home = GetEnv("XDG_CONFIG_HOME");
  if (user_config_home.empty()) {
    user_config_home = GetHomeDir() + "/.config";
  }
  return user_config_home;
}

// Use $XDG_DATA_HOME if available and fall back to $HOME/.local/share
// otherwise.
std::string GetUserDataHome() {
  std::string user_data_home = GetEnv("XDG_DATA_HOME");
  if (user_data_home.empty()) {
    user_data_home = GetHomeDir() + "/.local/share";
  }
  return user_data_home;
}

std::string GetBaseDirPath(BaseDir base_dir) {
  std::string dir_path;
  switch (base_dir) {
    case BaseDir::kConfigDir:
      dir_path = GetEnv(kEnvNameConfigDir);
      break;
    case BaseDir::kDataDir:
      dir_path = GetEnv(kEnvNameDataDir);
      break;
    case BaseDir::kCacheHome:
      dir_path = GetUserCacheHome() + "/anyverse";
      break;
    case BaseDir::kConfigHome:
      dir_path = GetUserConfigHome() + "/anyverse";
      break;
    case BaseDir::kDataHome:
      dir_path = GetUserDataHome() + "/anyverse";
      break;
    default:
      assert(false);
      break;
  }
  return dir_path;
}

void GetFiles(const std::string& path, std::vector<std::string>& files) {
  DIR* dir;
  struct dirent* ptr;
  if ((dir = opendir(path.c_str())) == NULL) {
    perror("Open dir error...");
    return;
  }

  while ((ptr = readdir(dir)) != NULL) {
    if (strcmp(ptr->d_name, ".") == 0 || strcmp(ptr->d_name, "..") == 0) {
      continue;
    } else if (ptr->d_type == 8) {
      std::string strFile;
      strFile = path;
      strFile += "/";
      strFile += ptr->d_name;
      files.push_back(strFile);
    } else {
      continue;
    }
  }
  closedir(dir);
}

}  // namespace mw_base

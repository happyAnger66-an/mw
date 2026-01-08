// Implements utilities to find paths to base directories relative to which
// various kinds of files should be located.
//
// The implementation is inspired by XDG base directory specification:
// https://standards.freedesktop.org/basedir-spec/latest/

#pragma once

#include <string>
#include <vector>

namespace mw_base {

enum class BaseDir {
  // *Dir is read-only and *Home is read-write.

  // Contains system-wide readable config files.
  // Path is also available in environment variable VOY_CONFIG_DIR.
  kConfigDir,
  // Contains system-wide readable data files.
  // Path is also available in environment variable VOY_DATA_DIR.
  kDataDir,
  // A user-level writable directory for storing caches across builds (e.g.
  // model files). Use $XDG_CACHE_HOME/voyager if available and fall back to
  // $HOME/.cache/voyager otherwise.
  // Note: This directory doesn't exist by default. If you need to use it in
  // code, please first check whether it exists.
  kCacheHome,
  // Contains system-wide writable data files.
  // Use $XDG_DATA_HOME if available and fall back to $HOME/.local/share
  // otherwise.
  kDataHome,
  // A user-level writable directories for storing config files. Use
  // $XDG_CONFIG_HOME/voyager if available and fall back to
  // $HOME/.config/voyager otherwise.
  // Note: This directory doesn't exist by default. If you need to use it in
  // code, please first check whether it exists.
  kConfigHome,
};

std::string GetEnv(const char* env_name);

// Returns absolute path to |base_dir|.
// Returns empty path on error.
std::string GetBaseDirPath(BaseDir base_dir);

void GetFiles(const std::string& path, std::vector<std::string>& files);

}  // namespace base

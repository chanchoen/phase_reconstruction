#include "infrastructure/platform/posix/user_cache_directory_reader.h"

#include "infrastructure/platform/posix/environment_path_reader.h"

namespace phase::infrastructure::platform::posix {

std::optional<std::filesystem::path> UserCacheDirectoryReader::Run() {
#if !defined(__APPLE__)
  const std::optional<std::filesystem::path> xdg = EnvironmentPathReader::Run("XDG_CACHE_HOME");
  if (xdg.has_value() && xdg->is_absolute()) {
    return *xdg / kApplicationFolder_;
  }
#endif
  const std::optional<std::filesystem::path> home = EnvironmentPathReader::Run("HOME");
  if (!home.has_value()) {
    return std::nullopt;
  }
#if defined(__APPLE__)
  return *home / "Library" / "Caches" / kApplicationFolder_;
#else
  return *home / ".cache" / kApplicationFolder_;
#endif
}

}  // namespace phase::infrastructure::platform::posix

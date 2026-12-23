#include "infrastructure/platform/windows/user_cache_directory_reader.h"

#include "infrastructure/platform/windows/environment_path_reader.h"

namespace phase::infrastructure::platform::windows {

std::optional<std::filesystem::path> UserCacheDirectoryReader::Run() {
  const std::optional<std::filesystem::path> local = EnvironmentPathReader::Run("LOCALAPPDATA");
  if (!local.has_value()) {
    return std::nullopt;
  }
  return *local / kApplicationFolder_ / "Cache";
}

}  // namespace phase::infrastructure::platform::windows

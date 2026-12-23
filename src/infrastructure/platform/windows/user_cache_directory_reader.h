#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_USER_CACHE_DIRECTORY_READER_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_USER_CACHE_DIRECTORY_READER_H_

#include <filesystem>
#include <optional>

namespace phase::infrastructure::platform::windows {

class UserCacheDirectoryReader {
 public:
  static std::optional<std::filesystem::path> Run();

  static constexpr const char* kApplicationFolder_ = "PhaseTransition";
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_USER_CACHE_DIRECTORY_READER_H_

#ifndef INFRASTRUCTURE_PLATFORM_POSIX_ENVIRONMENT_PATH_READER_H_
#define INFRASTRUCTURE_PLATFORM_POSIX_ENVIRONMENT_PATH_READER_H_

#include <filesystem>
#include <optional>
#include <string_view>

namespace phase::infrastructure::platform::posix {

class EnvironmentPathReader {
 public:
  static std::optional<std::filesystem::path> Run(std::string_view name);
};

}  // namespace phase::infrastructure::platform::posix

#endif  // INFRASTRUCTURE_PLATFORM_POSIX_ENVIRONMENT_PATH_READER_H_

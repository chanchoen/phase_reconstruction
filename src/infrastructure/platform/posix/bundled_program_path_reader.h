#ifndef INFRASTRUCTURE_PLATFORM_POSIX_BUNDLED_PROGRAM_PATH_READER_H_
#define INFRASTRUCTURE_PLATFORM_POSIX_BUNDLED_PROGRAM_PATH_READER_H_

#include <filesystem>
#include <optional>
#include <string_view>

namespace phase::infrastructure::platform::posix {

class BundledProgramPathReader {
 public:
  static std::optional<std::filesystem::path> Run(std::string_view program_name);
};

}  // namespace phase::infrastructure::platform::posix

#endif  // INFRASTRUCTURE_PLATFORM_POSIX_BUNDLED_PROGRAM_PATH_READER_H_

#ifndef INFRASTRUCTURE_PLATFORM_POSIX_EXECUTABLE_PATH_READER_H_
#define INFRASTRUCTURE_PLATFORM_POSIX_EXECUTABLE_PATH_READER_H_

#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace phase::infrastructure::platform::posix {

class ExecutablePathReader {
 public:
  static std::optional<std::filesystem::path> Run(std::string_view program_name);
  static bool IsExecutableFile(const std::filesystem::path& path);

 private:
  static std::vector<std::filesystem::path> SearchDirectories();
  static std::vector<std::filesystem::path> SplitSearchPath(const std::string& entries);

  static constexpr char kPathSeparator_ = '/';
  static constexpr char kSearchPathSeparator_ = ':';
  static constexpr std::array<const char*, 3> kFallbackDirectories_ = {
      "/opt/homebrew/bin", "/usr/local/bin", "/usr/bin"};
};

}  // namespace phase::infrastructure::platform::posix

#endif  // INFRASTRUCTURE_PLATFORM_POSIX_EXECUTABLE_PATH_READER_H_

#include "infrastructure/platform/posix/executable_path_reader.h"

#include <unistd.h>

#include <cstdlib>
#include <string>
#include <system_error>
#include <vector>

namespace phase::infrastructure::platform::posix {

std::optional<std::filesystem::path> ExecutablePathReader::Run(std::string_view program_name) {
  if (program_name.empty() || program_name.find(kPathSeparator_) != std::string_view::npos) {
    return std::nullopt;
  }
  for (const auto& directory : SearchDirectories()) {
    const std::filesystem::path candidate = directory / std::string(program_name);
    if (IsExecutableFile(candidate)) {
      std::error_code error;
      const std::filesystem::path absolute = std::filesystem::absolute(candidate, error);
      return error ? candidate : absolute;
    }
  }
  return std::nullopt;
}

std::vector<std::filesystem::path> ExecutablePathReader::SearchDirectories() {
  std::vector<std::filesystem::path> directories;
  if (const char* search_path = std::getenv("PATH"); search_path != nullptr) {
    directories = SplitSearchPath(search_path);
  }
  for (const auto* fallback : kFallbackDirectories_) {
    directories.emplace_back(fallback);
  }
  return directories;
}

std::vector<std::filesystem::path> ExecutablePathReader::SplitSearchPath(
    const std::string& entries) {
  std::vector<std::filesystem::path> directories;
  std::size_t begin = 0;
  while (begin <= entries.size()) {
    std::size_t end = entries.find(kSearchPathSeparator_, begin);
    if (end == std::string::npos) {
      end = entries.size();
    }
    if (end > begin) {
      directories.emplace_back(entries.substr(begin, end - begin));
    }
    begin = end + 1;
  }
  return directories;
}

bool ExecutablePathReader::IsExecutableFile(const std::filesystem::path& path) {
  std::error_code error;
  return std::filesystem::is_regular_file(path, error) && ::access(path.c_str(), X_OK) == 0;
}

}  // namespace phase::infrastructure::platform::posix

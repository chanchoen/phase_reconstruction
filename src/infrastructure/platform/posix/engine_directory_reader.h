#ifndef INFRASTRUCTURE_PLATFORM_POSIX_ENGINE_DIRECTORY_READER_H_
#define INFRASTRUCTURE_PLATFORM_POSIX_ENGINE_DIRECTORY_READER_H_

#include <filesystem>
#include <optional>

namespace phase::infrastructure::platform::posix {

class EngineDirectoryReader {
 public:
  static std::optional<std::filesystem::path> Run();

 private:
  static constexpr const char* kProgramLink_ = "/proc/self/exe";
};

}  // namespace phase::infrastructure::platform::posix

#endif  // INFRASTRUCTURE_PLATFORM_POSIX_ENGINE_DIRECTORY_READER_H_

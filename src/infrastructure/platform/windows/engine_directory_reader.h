#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_ENGINE_DIRECTORY_READER_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_ENGINE_DIRECTORY_READER_H_

#include <filesystem>
#include <optional>

namespace phase::infrastructure::platform::windows {

class EngineDirectoryReader {
 public:
  static std::optional<std::filesystem::path> Run();

 private:
  static constexpr int kPathBufferScale_ = 4;
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_ENGINE_DIRECTORY_READER_H_

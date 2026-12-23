#include "infrastructure/platform/windows/bundled_program_path_reader.h"

#include <string>

#include "infrastructure/platform/windows/engine_directory_reader.h"

namespace phase::infrastructure::platform::windows {

std::optional<std::filesystem::path> BundledProgramPathReader::Run(std::string_view program_name) {
  const std::optional<std::filesystem::path> directory = EngineDirectoryReader::Run();
  if (!directory.has_value()) {
    return std::nullopt;
  }
  const std::wstring program(program_name.begin(), program_name.end());
  return *directory / program / L"bin" / (program + L".exe");
}

}  // namespace phase::infrastructure::platform::windows

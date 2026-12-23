#include "infrastructure/platform/posix/bundled_program_path_reader.h"

#include <string>

#include "infrastructure/platform/posix/engine_directory_reader.h"

namespace phase::infrastructure::platform::posix {

std::optional<std::filesystem::path> BundledProgramPathReader::Run(std::string_view program_name) {
  const std::optional<std::filesystem::path> directory = EngineDirectoryReader::Run();
  if (!directory.has_value()) {
    return std::nullopt;
  }
  const std::string program(program_name);
  return *directory / program / "bin" / program;
}

}  // namespace phase::infrastructure::platform::posix

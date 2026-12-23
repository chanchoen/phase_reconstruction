#include "infrastructure/platform/posix/environment_path_reader.h"

#include <cstdlib>
#include <string>

namespace phase::infrastructure::platform::posix {

std::optional<std::filesystem::path> EnvironmentPathReader::Run(std::string_view name) {
  const std::string variable(name);
  if (const char* value = std::getenv(variable.c_str()); value != nullptr && *value != '\0') {
    return std::filesystem::path(value);
  }
  return std::nullopt;
}

}  // namespace phase::infrastructure::platform::posix

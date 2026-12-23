#include "infrastructure/platform/windows/environment_path_reader.h"

#include <cstdlib>
#include <cwchar>
#include <string>

namespace phase::infrastructure::platform::windows {

std::optional<std::filesystem::path> EnvironmentPathReader::Run(std::string_view name) {
  const std::wstring variable(name.begin(), name.end());
  if (const wchar_t* value = ::_wgetenv(variable.c_str()); value != nullptr && *value != L'\0') {
    return std::filesystem::path(value);
  }
  return std::nullopt;
}

}  // namespace phase::infrastructure::platform::windows

#include "infrastructure/platform/posix/engine_directory_reader.h"

#include <dlfcn.h>

#include <system_error>

namespace phase::infrastructure::platform::posix {

std::optional<std::filesystem::path> EngineDirectoryReader::Run() {
  Dl_info info;
  if (::dladdr(reinterpret_cast<const void*>(&EngineDirectoryReader::Run), &info) == 0 ||
      info.dli_fname == nullptr || info.dli_fname[0] == '\0') {
    return std::nullopt;
  }
  std::error_code error;
  std::filesystem::path module(info.dli_fname);
  if (!module.is_absolute()) {
    module = std::filesystem::absolute(module, error);
    if (error) {
      return std::nullopt;
    }
  }
  return module.parent_path();
}

}  // namespace phase::infrastructure::platform::posix

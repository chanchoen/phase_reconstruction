#include "infrastructure/platform/posix/engine_directory_reader.h"

#include <dlfcn.h>
#if !defined(__APPLE__)
#include <link.h>
#endif

#include <system_error>

namespace phase::infrastructure::platform::posix {

std::optional<std::filesystem::path> EngineDirectoryReader::Run() {
  Dl_info info;
#if !defined(__APPLE__)
  void* module_map = nullptr;
  if (::dladdr1(reinterpret_cast<const void*>(&EngineDirectoryReader::Run), &info, &module_map,
                RTLD_DL_LINKMAP) != 0 &&
      module_map != nullptr && static_cast<const link_map*>(module_map)->l_name[0] == '\0') {
    std::error_code link_error;
    const std::filesystem::path program = std::filesystem::read_symlink(kProgramLink_, link_error);
    if (!link_error) {
      return program.parent_path();
    }
  }
#endif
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

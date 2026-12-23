#include "infrastructure/platform/windows/engine_directory_reader.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace phase::infrastructure::platform::windows {

std::optional<std::filesystem::path> EngineDirectoryReader::Run() {
  HMODULE module = nullptr;
  if (!::GetModuleHandleExW(
          GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
          reinterpret_cast<LPCWSTR>(&EngineDirectoryReader::Run), &module)) {
    return std::nullopt;
  }
  wchar_t buffer[MAX_PATH * kPathBufferScale_];
  const DWORD length = ::GetModuleFileNameW(module, buffer, sizeof(buffer) / sizeof(buffer[0]));
  if (length == 0 || length >= sizeof(buffer) / sizeof(buffer[0])) {
    return std::nullopt;
  }
  return std::filesystem::path(buffer).parent_path();
}

}  // namespace phase::infrastructure::platform::windows

#include "infrastructure/platform/windows/shared_library.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "core/io/path/text_path_converter.h"

namespace phase::infrastructure::platform::windows {

std::unique_ptr<SharedLibrary> SharedLibrary::Open(const std::filesystem::path& path,
                                                   std::string* reason) {
  HMODULE handle = ::LoadLibraryExW(
      path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
  if (handle == nullptr) {
    if (reason != nullptr) {
      *reason = "LoadLibrary failed with error " + std::to_string(::GetLastError());
    }
    return nullptr;
  }
  return std::unique_ptr<SharedLibrary>(new SharedLibrary(handle));
}

std::unique_ptr<SharedLibrary> SharedLibrary::OpenSystem(const std::string& name,
                                                         std::string* reason) {
  HMODULE handle = ::LoadLibraryExW(core::io::TextPathConverter::Run(name).c_str(), nullptr,
                                    LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (handle == nullptr) {
    if (reason != nullptr) {
      *reason = "LoadLibrary failed with error " + std::to_string(::GetLastError());
    }
    return nullptr;
  }
  return std::unique_ptr<SharedLibrary>(new SharedLibrary(handle));
}

std::string SharedLibrary::FileName(const std::string& stem, [[maybe_unused]] int major_version) {
  return stem + ".dll";
}

SharedLibrary::SharedLibrary(void* handle) : handle_(handle) {}

SharedLibrary::~SharedLibrary() {
  if (handle_ != nullptr) {
    ::FreeLibrary(static_cast<HMODULE>(handle_));
  }
}

void* SharedLibrary::Symbol(const char* name) const {
  return reinterpret_cast<void*>(::GetProcAddress(static_cast<HMODULE>(handle_), name));
}

}  // namespace phase::infrastructure::platform::windows

#include "infrastructure/platform/posix/shared_library.h"

#include <dlfcn.h>

namespace phase::infrastructure::platform::posix {

std::unique_ptr<SharedLibrary> SharedLibrary::Open(const std::filesystem::path& path,
                                                   std::string* reason) {
  void* handle = ::dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (handle == nullptr) {
    if (reason != nullptr) {
      const char* error = ::dlerror();
      *reason = error != nullptr ? error : "dlopen failed";
    }
    return nullptr;
  }
  return std::unique_ptr<SharedLibrary>(new SharedLibrary(handle));
}

std::unique_ptr<SharedLibrary> SharedLibrary::OpenSystem(const std::string& name,
                                                         std::string* reason) {
  return Open(name, reason);
}

std::string SharedLibrary::FileName(const std::string& stem, int major_version) {
#if defined(__APPLE__)
  return "lib" + stem + "." + std::to_string(major_version) + ".dylib";
#else
  return "lib" + stem + ".so." + std::to_string(major_version);
#endif
}

SharedLibrary::SharedLibrary(void* handle) : handle_(handle) {}

SharedLibrary::~SharedLibrary() {
  if (handle_ != nullptr) {
    ::dlclose(handle_);
  }
}

void* SharedLibrary::Symbol(const char* name) const {
  return ::dlsym(handle_, name);
}

}  // namespace phase::infrastructure::platform::posix

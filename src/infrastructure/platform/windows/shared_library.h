#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_SHARED_LIBRARY_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_SHARED_LIBRARY_H_

#include <filesystem>
#include <memory>
#include <string>

namespace phase::infrastructure::platform::windows {

class SharedLibrary {
 public:
  static std::unique_ptr<SharedLibrary> Open(const std::filesystem::path& path,
                                             std::string* reason);

  static std::unique_ptr<SharedLibrary> OpenSystem(const std::string& name, std::string* reason);

  static std::string FileName(const std::string& stem, int major_version);

  ~SharedLibrary();
  SharedLibrary(const SharedLibrary&) = delete;
  SharedLibrary& operator=(const SharedLibrary&) = delete;

  void* Symbol(const char* name) const;

 private:
  explicit SharedLibrary(void* handle);

  void* handle_ = nullptr;
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_SHARED_LIBRARY_H_

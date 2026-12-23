#ifndef INFRASTRUCTURE_PLATFORM_POSIX_HIGH_PERFORMANCE_ADAPTER_FINDER_H_
#define INFRASTRUCTURE_PLATFORM_POSIX_HIGH_PERFORMANCE_ADAPTER_FINDER_H_

#include <string>

namespace phase::infrastructure::platform::posix {

class GpuAdapter {
 public:
  int enumeration_index() const;
  void set_enumeration_index(int enumeration_index);
  const std::string& description() const;
  void set_description(const std::string& description);

 private:
  int enumeration_index_ = 0;
  std::string description_;
};

class HighPerformanceAdapterFinder {
 public:
  static GpuAdapter Run();
};

}  // namespace phase::infrastructure::platform::posix

#endif  // INFRASTRUCTURE_PLATFORM_POSIX_HIGH_PERFORMANCE_ADAPTER_FINDER_H_

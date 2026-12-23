#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_HIGH_PERFORMANCE_ADAPTER_FINDER_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_HIGH_PERFORMANCE_ADAPTER_FINDER_H_

#include <string>

struct DXGI_ADAPTER_DESC1;
struct IDXGIAdapter3;

namespace phase::infrastructure::platform::windows {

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
  static IDXGIAdapter3* OpenAdapter();

 private:
  static GpuAdapter Adapter(int enumeration_index, const std::string& description);
  static std::string ToUtf8(const wchar_t* text);
  static bool IsSameAdapter(const DXGI_ADAPTER_DESC1& lhs, const DXGI_ADAPTER_DESC1& rhs);
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_HIGH_PERFORMANCE_ADAPTER_FINDER_H_

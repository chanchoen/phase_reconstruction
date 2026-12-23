#include "infrastructure/platform/windows/memory_pressure_monitor.h"

#include "infrastructure/platform/windows/high_performance_adapter_finder.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <dxgi1_6.h>
#include <windows.h>

#pragma comment(lib, "dxgi.lib")

namespace phase::infrastructure::platform::windows {
MemoryPressureMonitor::MemoryPressureMonitor()
    : low_memory_(CreateMemoryResourceNotification(LowMemoryResourceNotification)),
      adapter_(HighPerformanceAdapterFinder::OpenAdapter()) {}

MemoryPressureMonitor::~MemoryPressureMonitor() {
  if (adapter_ != nullptr) {
    adapter_->Release();
  }
  if (low_memory_ != nullptr) {
    CloseHandle(static_cast<HANDLE>(low_memory_));
  }
}

domain::capability::MemoryPressure MemoryPressureMonitor::Read() const {
  return CalculateHigher(ReadRamPressure(), ReadVideoPressure());
}

domain::capability::MemoryPressure MemoryPressureMonitor::ReadRamPressure() const {
  BOOL is_low = FALSE;
  if (low_memory_ == nullptr ||
      QueryMemoryResourceNotification(static_cast<HANDLE>(low_memory_), &is_low) == 0) {
    return domain::capability::MemoryPressure::kNormal;
  }
  return is_low != FALSE ? domain::capability::MemoryPressure::kWarning
                         : domain::capability::MemoryPressure::kNormal;
}

domain::capability::MemoryPressure MemoryPressureMonitor::ReadVideoPressure() const {
  DXGI_QUERY_VIDEO_MEMORY_INFO memory{};
  if (adapter_ == nullptr ||
      FAILED(adapter_->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &memory))) {
    return domain::capability::MemoryPressure::kNormal;
  }
  if (memory.CurrentUsage > memory.Budget) {
    return domain::capability::MemoryPressure::kCritical;
  }
  if (static_cast<double>(memory.CurrentUsage) >
      static_cast<double>(memory.Budget) * kVideoWarningRatio_) {
    return domain::capability::MemoryPressure::kWarning;
  }
  return domain::capability::MemoryPressure::kNormal;
}

domain::capability::MemoryPressure MemoryPressureMonitor::CalculateHigher(
    domain::capability::MemoryPressure first, domain::capability::MemoryPressure second) {
  return static_cast<int>(first) >= static_cast<int>(second) ? first : second;
}

}  // namespace phase::infrastructure::platform::windows

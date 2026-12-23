#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_MEMORY_PRESSURE_MONITOR_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_MEMORY_PRESSURE_MONITOR_H_

#include "domain/capability/memory_pressure.h"

struct IDXGIAdapter3;

namespace phase::infrastructure::platform::windows {

class MemoryPressureMonitor {
 public:
  MemoryPressureMonitor();
  ~MemoryPressureMonitor();
  MemoryPressureMonitor(const MemoryPressureMonitor&) = delete;
  MemoryPressureMonitor& operator=(const MemoryPressureMonitor&) = delete;

  domain::capability::MemoryPressure Read() const;

 private:
  static constexpr double kVideoWarningRatio_ = 0.9;

  domain::capability::MemoryPressure ReadRamPressure() const;
  domain::capability::MemoryPressure ReadVideoPressure() const;
  static domain::capability::MemoryPressure CalculateHigher(
      domain::capability::MemoryPressure first, domain::capability::MemoryPressure second);

  void* low_memory_ = nullptr;
  IDXGIAdapter3* adapter_ = nullptr;
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_MEMORY_PRESSURE_MONITOR_H_

#ifndef INFRASTRUCTURE_PLATFORM_POSIX_MEMORY_PRESSURE_MONITOR_H_
#define INFRASTRUCTURE_PLATFORM_POSIX_MEMORY_PRESSURE_MONITOR_H_

#include <atomic>

#include "domain/capability/memory_pressure.h"

namespace phase::infrastructure::platform::posix {

class MemoryPressureMonitor {
 public:
  MemoryPressureMonitor();
  ~MemoryPressureMonitor();
  MemoryPressureMonitor(const MemoryPressureMonitor&) = delete;
  MemoryPressureMonitor& operator=(const MemoryPressureMonitor&) = delete;

  domain::capability::MemoryPressure Read() const;

 private:
  struct State {
    void* source = nullptr;
    std::atomic<int> level{0};
  };

  static void ReceivePressure(void* context);
  static void ReleaseState(void* context);
  static domain::capability::MemoryPressure CalculatePressure(unsigned long flags);

  State* state_ = nullptr;
};

}  // namespace phase::infrastructure::platform::posix

#endif  // INFRASTRUCTURE_PLATFORM_POSIX_MEMORY_PRESSURE_MONITOR_H_

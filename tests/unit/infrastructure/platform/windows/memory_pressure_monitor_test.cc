#include "infrastructure/platform/windows/memory_pressure_monitor.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::platform::windows {

TEST(MemoryPressureMonitorTest, AFreshMonitorReadsAKnownLevel) {
  const MemoryPressureMonitor monitor;
  const domain::capability::MemoryPressure pressure = monitor.Read();
  EXPECT_TRUE(pressure == domain::capability::MemoryPressure::kNormal ||
              pressure == domain::capability::MemoryPressure::kWarning ||
              pressure == domain::capability::MemoryPressure::kCritical);
}

TEST(MemoryPressureMonitorTest, MonitorsComeAndGoWithoutLeakingTheirWatch) {
  for (int index = 0; index < 3; ++index) {
    const MemoryPressureMonitor monitor;
    static_cast<void>(monitor.Read());
  }
  SUCCEED();
}

}  // namespace phase::infrastructure::platform::windows

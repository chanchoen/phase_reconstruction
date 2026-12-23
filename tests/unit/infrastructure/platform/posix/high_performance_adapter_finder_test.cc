#include "infrastructure/platform/posix/high_performance_adapter_finder.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::platform::posix {

TEST(HighPerformanceAdapterFinderTest, ReportsTheFirstAdapterWithoutADescription) {
  const GpuAdapter adapter = HighPerformanceAdapterFinder::Run();
  EXPECT_EQ(adapter.enumeration_index(), 0);
  EXPECT_TRUE(adapter.description().empty());
}

}  // namespace phase::infrastructure::platform::posix

#include "infrastructure/platform/windows/system_memory_reader.h"

#include <gtest/gtest.h>

#include <cstdint>

#include "domain/capability/available_memory.h"

namespace phase::infrastructure::platform::windows {

TEST(SystemMemoryReaderTest, ReadsFreeRamOnThisMachine) {
  const domain::capability::AvailableMemory available = SystemMemoryReader::Run();
  ASSERT_TRUE(available.ram_bytes().has_value());
  EXPECT_GT(*available.ram_bytes(), std::uint64_t{1} << 20);
}

TEST(SystemMemoryReaderTest, ReadsFreeVramWhenTheMachineHasAGpu) {
  const domain::capability::AvailableMemory available = SystemMemoryReader::Run();
  if (!available.vram_bytes().has_value()) {
    GTEST_SKIP() << "this machine has no hardware GPU adapter";
  }
  EXPECT_GT(*available.vram_bytes(), std::uint64_t{1} << 20);
}

}  // namespace phase::infrastructure::platform::windows

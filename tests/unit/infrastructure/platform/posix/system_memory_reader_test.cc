#include "infrastructure/platform/posix/system_memory_reader.h"

#include <gtest/gtest.h>

#include <cstdint>

#include "domain/capability/available_memory.h"

namespace phase::infrastructure::platform::posix {

TEST(SystemMemoryReaderTest, ReadsFreeRamOnThisMachine) {
  const domain::capability::AvailableMemory available = SystemMemoryReader::Run();
  ASSERT_TRUE(available.ram_bytes().has_value());
  EXPECT_GT(*available.ram_bytes(), std::uint64_t{1} << 20);
}

TEST(SystemMemoryReaderTest, UnifiedMemoryHasNoSeparateVramAmount) {
  EXPECT_FALSE(SystemMemoryReader::Run().vram_bytes().has_value());
}

}  // namespace phase::infrastructure::platform::posix

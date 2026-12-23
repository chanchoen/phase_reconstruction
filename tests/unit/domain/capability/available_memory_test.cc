#include "domain/capability/available_memory.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>

namespace phase::domain::capability {

TEST(AvailableMemoryTest, StartsWithBothAmountsUnknown) {
  AvailableMemory memory;
  EXPECT_FALSE(memory.ram_bytes().has_value());
  EXPECT_FALSE(memory.vram_bytes().has_value());
}

TEST(AvailableMemoryTest, KeepsTheAmountsItIsGiven) {
  AvailableMemory memory;
  memory.set_ram_bytes(std::uint64_t{1} << 34);
  memory.set_vram_bytes(std::uint64_t{1} << 33);
  ASSERT_TRUE(memory.ram_bytes().has_value());
  ASSERT_TRUE(memory.vram_bytes().has_value());
  EXPECT_EQ(*memory.ram_bytes(), std::uint64_t{1} << 34);
  EXPECT_EQ(*memory.vram_bytes(), std::uint64_t{1} << 33);
  memory.set_vram_bytes(std::nullopt);
  EXPECT_FALSE(memory.vram_bytes().has_value());
}

}  // namespace phase::domain::capability

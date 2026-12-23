#include "infrastructure/platform/windows/peak_memory_reader.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

namespace phase::infrastructure::platform::windows {

TEST(PeakMemoryReaderTest, ReportsAPositivePeakInBytes) {
  EXPECT_GT(PeakMemoryReader::Run(), std::size_t{1} << 20);
}

TEST(PeakMemoryReaderTest, PeakNeverShrinksAndCoversATouchedBlock) {
  static constexpr std::size_t kBlockBytes = std::size_t{64} << 20;
  const std::size_t before = PeakMemoryReader::Run();
  std::vector<unsigned char> block(kBlockBytes, 1);
  const std::size_t during = PeakMemoryReader::Run();
  EXPECT_EQ(block.back(), 1);
  block.clear();
  block.shrink_to_fit();
  const std::size_t after = PeakMemoryReader::Run();
  EXPECT_GE(during, before);
  EXPECT_GE(during, kBlockBytes);
  EXPECT_GE(after, during);
}

}  // namespace phase::infrastructure::platform::windows

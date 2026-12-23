#include "core/util/memory_budget/mebibyte_text_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>

namespace phase::core::util {

struct MebibyteTextRun {
  static constexpr std::size_t kMebibyte_ = std::size_t{1} << 20;
};

TEST(MebibyteTextCalculatorTest, WritesWholeMebibytesRoundedDown) {
  EXPECT_EQ(MebibyteTextCalculator::Run(0), "0");
  EXPECT_EQ(MebibyteTextCalculator::Run(3 * MebibyteTextRun::kMebibyte_), "3");
  EXPECT_EQ(MebibyteTextCalculator::Run(2 * MebibyteTextRun::kMebibyte_ - 1), "1");
}

}  // namespace phase::core::util

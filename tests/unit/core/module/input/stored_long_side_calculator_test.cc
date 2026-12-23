#include "core/module/input/stored_long_side_calculator.h"

#include <gtest/gtest.h>

#include "domain/frame/stored_image_size_policy.h"

namespace phase::core::module {

TEST(StoredLongSideCalculatorTest, ZeroAsksForTheStoredSize) {
  EXPECT_EQ(StoredLongSideCalculator::Run(0), domain::frame::StoredImageSizePolicy::kMaxLongSide_);
}

TEST(StoredLongSideCalculatorTest, KeepsASmallerRequestAndLimitsALargerOne) {
  constexpr int kLimit = domain::frame::StoredImageSizePolicy::kMaxLongSide_;
  EXPECT_EQ(StoredLongSideCalculator::Run(kLimit / 2), kLimit / 2);
  EXPECT_EQ(StoredLongSideCalculator::Run(kLimit), kLimit);
  EXPECT_EQ(StoredLongSideCalculator::Run(kLimit * 2), kLimit);
}

}  // namespace phase::core::module

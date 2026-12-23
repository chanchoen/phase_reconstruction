#include "core/geometry/optimization/max_long_side_suggestion_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <utility>
#include <vector>

#include "core/geometry/image/long_side_limit_size_calculator.h"
#include "domain/frame/stored_image_size_policy.h"

namespace phase::core::geometry {

static std::vector<std::pair<int, int>> DslrImages(int count) {
  return std::vector<std::pair<int, int>>(
      static_cast<std::size_t>(count),
      LongSideLimitSizeCalculator::Run(1752, 1168,
                                       domain::frame::StoredImageSizePolicy::kMaxLongSide_));
}

static domain::splat::SplatRasterizerMemoryBudget Budget(std::size_t bytes,
                                                         bool covers_host_memory) {
  domain::splat::SplatRasterizerMemoryBudget budget;
  budget.set_bytes(bytes);
  budget.set_covers_host_memory(covers_host_memory);
  return budget;
}

static std::size_t RequiredBytes(const std::vector<std::pair<int, int>>& sizes, int long_side) {
  return MaxLongSideSuggestionCalculator::Run(sizes, long_side, 1000000, 3, std::size_t{2} << 30,
                                              Budget(0, true))
      .required_bytes();
}

TEST(MaxLongSideSuggestionCalculator, AnUnknownBudgetAlwaysFits) {
  const MaxLongSideSuggestion suggestion = MaxLongSideSuggestionCalculator::Run(
      DslrImages(795), 0, 1000000, 3, std::size_t{2} << 30, {});
  EXPECT_TRUE(suggestion.fits());
  EXPECT_EQ(suggestion.suggested_max_long_side(), 0);
  EXPECT_GT(suggestion.required_bytes(), 0u);
}

TEST(MaxLongSideSuggestionCalculator, TheScannetDefaultsFitASixteenGigabyteMac) {
  const domain::splat::SplatRasterizerMemoryBudget budget = Budget(std::size_t{12700} << 20, true);
  const MaxLongSideSuggestion suggestion = MaxLongSideSuggestionCalculator::Run(
      DslrImages(795), 0, 1000000, 3, std::size_t{2} << 30, budget);
  EXPECT_TRUE(suggestion.fits());
  RecordProperty("required_mib", static_cast<int>(suggestion.required_bytes() >> 20));
}

TEST(MaxLongSideSuggestionCalculator, SuggestsTheLargestLongSideThatFits) {
  const std::vector<std::pair<int, int>> sizes = DslrImages(200);
  for (const auto& long_side : MaxLongSideSuggestionCalculator::kLongSides_) {
    const MaxLongSideSuggestion suggestion = MaxLongSideSuggestionCalculator::Run(
        sizes, 0, 1000000, 3, std::size_t{2} << 30, Budget(RequiredBytes(sizes, long_side), true));
    EXPECT_FALSE(suggestion.fits());
    EXPECT_EQ(suggestion.suggested_max_long_side(), long_side);
  }
}

TEST(MaxLongSideSuggestionCalculator, SuggestsNothingWhenNoLongSideFits) {
  const std::vector<std::pair<int, int>> sizes = DslrImages(200);
  const std::size_t smallest =
      RequiredBytes(sizes, MaxLongSideSuggestionCalculator::kLongSides_.back());
  const MaxLongSideSuggestion none = MaxLongSideSuggestionCalculator::Run(
      sizes, 0, 1000000, 3, std::size_t{2} << 30, Budget(smallest - 1, true));
  EXPECT_FALSE(none.fits());
  EXPECT_EQ(none.suggested_max_long_side(), 0);
}

}  // namespace phase::core::geometry

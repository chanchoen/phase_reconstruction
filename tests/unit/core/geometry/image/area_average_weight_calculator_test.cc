#include "core/geometry/image/area_average_weight_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

namespace phase::core::geometry {

TEST(AreaAverageWeightCalculatorTest, FractionalFootprintsSumToOne) {
  const std::vector<std::vector<AreaAverageWeight>> weights =
      AreaAverageWeightCalculator::Run(3, 2);
  ASSERT_EQ(weights.size(), 2u);
  ASSERT_EQ(weights[0].size(), 2u);
  EXPECT_EQ(weights[0][0].source(), 0);
  EXPECT_NEAR(weights[0][0].weight(), 1.0f / 1.5f, 1e-6f);
  EXPECT_EQ(weights[0][1].source(), 1);
  EXPECT_NEAR(weights[0][1].weight(), 0.5f / 1.5f, 1e-6f);
  for (const auto& footprint : AreaAverageWeightCalculator::Run(1752, 1600)) {
    float sum = 0.0f;
    for (const auto& entry : footprint) {
      sum += entry.weight();
    }
    EXPECT_NEAR(sum, 1.0f, 1e-5f);
  }
}

TEST(AreaAverageWeightCalculatorTest, NonPositiveLengthsGiveNoWeights) {
  EXPECT_TRUE(AreaAverageWeightCalculator::Run(0, 4).empty());
  EXPECT_TRUE(AreaAverageWeightCalculator::Run(4, 0).empty());
}

}  // namespace phase::core::geometry

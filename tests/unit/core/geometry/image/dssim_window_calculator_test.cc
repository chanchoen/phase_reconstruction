#include "core/geometry/image/dssim_window_calculator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <numeric>

namespace phase::core::geometry {

TEST(DssimWindowCalculator, NormalizedWeightsAndInImageTapMasses) {
  const domain::frame::DssimWindow window = *DssimWindowCalculator::Run(20, 3);
  const double total = std::accumulate(window.weights().begin(), window.weights().end(), 0.0);
  EXPECT_NEAR(total, 1.0, 1e-15);
  EXPECT_NEAR(window.weights()[5] / window.weights()[6], std::exp(1.0 / (2.0 * 1.5 * 1.5)), 1e-12);
  ASSERT_EQ(window.row_mass().size(), 20u);
  ASSERT_EQ(window.column_mass().size(), 3u);
  EXPECT_NEAR(window.row_mass()[10], 1.0, 1e-15);
  EXPECT_NEAR(window.row_mass()[0],
              std::accumulate(window.weights().begin() + 5, window.weights().end(), 0.0), 1e-15);
  EXPECT_NEAR(window.row_mass()[19], window.row_mass()[0], 1e-15);
  EXPECT_NEAR(window.column_mass()[1],
              window.weights()[4] + window.weights()[5] + window.weights()[6], 1e-15);
}

TEST(DssimWindowCalculator, RejectsEmptySizes) {
  EXPECT_FALSE(DssimWindowCalculator::Run(0, 4).has_value());
  EXPECT_FALSE(DssimWindowCalculator::Run(4, -1).has_value());
}

}  // namespace phase::core::geometry

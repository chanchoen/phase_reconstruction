#include "core/geometry/sampling/occupied_voxel_count_calculator.h"

#include <gtest/gtest.h>

namespace phase::core::geometry {

TEST(OccupiedVoxelCountCalculatorTest, CountsEachVoxelThatHoldsAPointOnce) {
  Eigen::MatrixXf points(4, 3);
  points << 0.1f, 0.1f, 0.1f, 0.2f, 0.2f, 0.2f, 1.5f, 0.1f, 0.1f, 0.1f, 2.5f, 0.1f;

  EXPECT_EQ(OccupiedVoxelCountCalculator::Run(points, 1.0f), 3u);
  EXPECT_EQ(OccupiedVoxelCountCalculator::Run(points, 10.0f), 1u);
}

TEST(OccupiedVoxelCountCalculatorTest, CountsNoVoxelWithoutPoints) {
  EXPECT_EQ(OccupiedVoxelCountCalculator::Run(Eigen::MatrixXf(0, 3), 1.0f), 0u);
}

}  // namespace phase::core::geometry

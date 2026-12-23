#include "core/geometry/sampling/view_supported_point_row_calculator_with_voxel_hash.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include "core/geometry/sampling/voxel_view_set.h"

namespace phase::core::geometry {

TEST(ViewSupportedPointRowCalculatorWithVoxelHashTest, KeepsThePointsOfVoxelsSeenFromTwoViews) {
  Eigen::MatrixXf positions(5, 3);
  positions << 0.01f, 0.01f, 0.01f, 0.015f, 0.01f, 0.01f, 0.05f, 0.01f, 0.01f, 0.055f, 0.01f, 0.01f,
      0.09f, 0.01f, 0.01f;
  Eigen::VectorXi views(5);
  views << 0, 1, 2, 2, 3;
  EXPECT_EQ(ViewSupportedPointRowCalculatorWithVoxelHash::Run(positions, views, 0.02f, 2),
            (std::vector<Eigen::Index>{0, 1}));
}

TEST(ViewSupportedPointRowCalculatorWithVoxelHashTest, OneViewKeepsEveryPoint) {
  Eigen::MatrixXf positions(3, 3);
  positions << 0.01f, 0.01f, 0.01f, 0.05f, 0.01f, 0.01f, 0.09f, 0.01f, 0.01f;
  const Eigen::VectorXi views = Eigen::VectorXi::Zero(3);
  EXPECT_EQ(ViewSupportedPointRowCalculatorWithVoxelHash::Run(positions, views, 0.02f, 1),
            (std::vector<Eigen::Index>{0, 1, 2}));
}

TEST(ViewSupportedPointRowCalculatorWithVoxelHashTest, CountsAtMostTheCountedViews) {
  const std::size_t count = VoxelViewSet::kMaxViewCount_;
  const Eigen::MatrixXf positions =
      Eigen::MatrixXf::Constant(static_cast<Eigen::Index>(count), 3, 0.005f);
  const Eigen::VectorXi views =
      Eigen::VectorXi::LinSpaced(static_cast<Eigen::Index>(count), 0, static_cast<int>(count) - 1);
  EXPECT_EQ(
      ViewSupportedPointRowCalculatorWithVoxelHash::Run(positions, views, 0.02f, count + 3).size(),
      count);
}

TEST(ViewSupportedPointRowCalculatorWithVoxelHashTest, InvalidInputKeepsNothing) {
  const Eigen::MatrixXf positions = Eigen::MatrixXf::Zero(2, 3);
  EXPECT_TRUE(ViewSupportedPointRowCalculatorWithVoxelHash::Run(positions, Eigen::VectorXi::Zero(1),
                                                                0.02f, 2)
                  .empty());
  EXPECT_TRUE(
      ViewSupportedPointRowCalculatorWithVoxelHash::Run(positions, Eigen::Vector2i(0, 1), 0.0f, 2)
          .empty());
}

}  // namespace phase::core::geometry

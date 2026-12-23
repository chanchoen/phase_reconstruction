#include "core/module/reconstruction/depth_estimation/sparse_point_cloud_merge_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>

namespace phase::core::module {

static domain::frame::SparseModel CornerModel() {
  domain::frame::SparseModel model;
  model.point_positions() = Eigen::MatrixXf::Zero(2, 3);
  model.point_positions().row(1) << 1.0f, 0.0f, 0.0f;
  model.point_colors().setConstant(2, 3, std::uint8_t{90});
  model.point_errors().setConstant(2, 0.5f);
  return model;
}

static domain::geometry::PointCloud LineCloud(Eigen::Index count) {
  domain::geometry::PointCloud cloud;
  cloud.positions().resize(count, 3);
  for (Eigen::Index row = 0; row < count; ++row) {
    cloud.positions().row(row) << 0.5f + static_cast<float>(row), 0.5f, 0.5f;
  }
  cloud.colors().setConstant(count, 3, std::uint8_t{200});
  return cloud;
}

TEST(SparsePointCloudMergeCalculatorTest, AppendsCloudPointsAfterTheSparsePointsWithinTheBudget) {
  const domain::frame::SparseModel merged =
      SparsePointCloudMergeCalculator::Run(CornerModel(), LineCloud(6), 0.05f, 5);

  ASSERT_EQ(merged.point_positions().rows(), 5);
  EXPECT_EQ(merged.point_positions().row(1), CornerModel().point_positions().row(1));
  EXPECT_EQ(merged.point_colors()(0, 0), 90);
  EXPECT_EQ(merged.point_colors()(4, 0), 200);
  EXPECT_FLOAT_EQ(merged.point_errors()(0), 0.5f);
  EXPECT_FLOAT_EQ(merged.point_errors()(4), 0.0f);
}

TEST(SparsePointCloudMergeCalculatorTest, KeepsOnlyTheSparsePointsWhenTheyFillTheBudget) {
  const domain::frame::SparseModel merged =
      SparsePointCloudMergeCalculator::Run(CornerModel(), LineCloud(6), 0.05f, 2);

  EXPECT_EQ(merged.point_positions().rows(), 2);
}

TEST(SparsePointCloudMergeCalculatorTest, MergesPositionsAloneWhenNeitherSideHasColors) {
  domain::frame::SparseModel positions_only;
  positions_only.point_positions() = Eigen::MatrixXf::Zero(1, 3);
  domain::geometry::PointCloud cloud;
  cloud.positions() = LineCloud(3).positions();

  const domain::frame::SparseModel merged =
      SparsePointCloudMergeCalculator::Run(positions_only, cloud, 0.05f, 10);

  EXPECT_EQ(merged.point_positions().rows(), 4);
  EXPECT_EQ(merged.point_colors().rows(), 0);
}

}  // namespace phase::core::module

#include "core/geometry/sampling/sparse_model_point_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace phase::core::geometry {

TEST(SparseModelPointCalculator, FillsThePointColumnsWithUnknownErrorsAndNumberedIds) {
  domain::geometry::PointCloud cloud;
  cloud.positions().resize(2, 3);
  cloud.positions() << 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f;
  domain::frame::SparseModel model;
  SparseModelPointCalculator::Run(cloud, &model);
  EXPECT_EQ(model.point_positions(), cloud.positions());
  EXPECT_EQ(model.point_colors().rows(), 2);
  EXPECT_EQ(model.point_colors()(1, 2), SparseModelPointCalculator::kMissingColorValue_);
  EXPECT_FLOAT_EQ(model.point_errors()(0), -1.0f);
  EXPECT_EQ(model.point_track_lengths()(1), 0);
  EXPECT_EQ(model.point_ids(), (std::vector<std::uint64_t>{1, 2}));
  EXPECT_TRUE(model.IsValid());
}

TEST(SparseModelPointCalculator, KeepsTheCloudsColors) {
  domain::geometry::PointCloud cloud;
  cloud.positions() = Eigen::MatrixXf::Zero(1, 3);
  cloud.colors().resize(1, 3);
  cloud.colors() << 10, 20, 30;
  domain::frame::SparseModel model;
  SparseModelPointCalculator::Run(cloud, &model);
  EXPECT_EQ(model.point_colors()(0, 1), 20);
}

}  // namespace phase::core::geometry

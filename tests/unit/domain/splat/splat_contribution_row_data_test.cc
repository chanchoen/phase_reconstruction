#include "domain/splat/splat_contribution_row_data.h"

#include <gtest/gtest.h>

namespace phase::domain::splat {

TEST(SplatContributionRowDataTest, StartsWithoutRowData) {
  const SplatContributionRowData row_data;
  EXPECT_FALSE(row_data.HasRayFrames());
  EXPECT_FALSE(row_data.HasRowLabels());
}

TEST(SplatContributionRowDataTest, KeepsTheRayFramesAndTheirIntrinsics) {
  SplatContributionRowData row_data;
  row_data.set_ray_frames(SplatContributionRowData::RayFrameMatrix::Ones(3, 9));
  row_data.set_ray_intrinsics(Eigen::Vector4f(1.0f, 2.0f, 3.0f, 4.0f));
  EXPECT_TRUE(row_data.HasRayFrames());
  EXPECT_FALSE(row_data.HasRowLabels());
  EXPECT_EQ(row_data.ray_frames().rows(), 3);
  EXPECT_EQ(row_data.ray_intrinsics()(2), 3.0f);
}

TEST(SplatContributionRowDataTest, KeepsTheRowLabels) {
  SplatContributionRowData row_data;
  row_data.set_row_labels(Eigen::VectorXi::Constant(4, 7));
  EXPECT_TRUE(row_data.HasRowLabels());
  EXPECT_EQ(row_data.row_labels()(3), 7);
}

}  // namespace phase::domain::splat

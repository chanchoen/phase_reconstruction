#include "core/geometry/sampling/view_point_selector_with_voxel_hash.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include "core/geometry/sampling/voxel_view_set.h"

namespace phase::core::geometry {

TEST(ViewPointSelectorWithVoxelHashTest, KeepsOnePointPerViewInEachVoxel) {
  Eigen::MatrixXf positions(4, 3);
  positions << 0.01f, 0.01f, 0.01f, 0.015f, 0.01f, 0.01f, 0.012f, 0.01f, 0.01f, 0.05f, 0.01f, 0.01f;
  const Eigen::Vector4i views(0, 0, 1, 0);
  const ViewPointSelection selection =
      ViewPointSelectorWithVoxelHash::Run(positions, views, 0.02f, 10);
  EXPECT_EQ(selection.rows(), (std::vector<Eigen::Index>{0, 2, 3}));
  EXPECT_FLOAT_EQ(selection.voxel_size(), 0.02f);
}

TEST(ViewPointSelectorWithVoxelHashTest, KeepsAtMostAFewViewsPerVoxel) {
  const std::size_t count = VoxelViewSet::kMaxViewCount_ + 2;
  const Eigen::MatrixXf positions =
      Eigen::MatrixXf::Constant(static_cast<Eigen::Index>(count), 3, 0.005f);
  const Eigen::VectorXi views =
      Eigen::VectorXi::LinSpaced(static_cast<Eigen::Index>(count), 0, static_cast<int>(count) - 1);
  const ViewPointSelection selection =
      ViewPointSelectorWithVoxelHash::Run(positions, views, 0.02f, 10);
  EXPECT_EQ(selection.rows().size(), VoxelViewSet::kMaxViewCount_);
}

TEST(ViewPointSelectorWithVoxelHashTest, DoublesTheVoxelUntilTheVoxelCountFits) {
  Eigen::MatrixXf positions(4, 3);
  positions << 0.01f, 0.0f, 0.0f, 0.03f, 0.0f, 0.0f, 0.05f, 0.0f, 0.0f, 0.07f, 0.0f, 0.0f;
  const Eigen::VectorXi views = Eigen::VectorXi::Zero(4);
  const ViewPointSelection selection =
      ViewPointSelectorWithVoxelHash::Run(positions, views, 0.02f, 2);
  EXPECT_FLOAT_EQ(selection.voxel_size(), 0.04f);
  EXPECT_EQ(selection.rows(), (std::vector<Eigen::Index>{0, 2}));
}

TEST(ViewPointSelectorWithVoxelHashTest, SelectsNothingFromAMalformedInput) {
  EXPECT_TRUE(ViewPointSelectorWithVoxelHash::Run(Eigen::MatrixXf::Zero(2, 3),
                                                  Eigen::VectorXi::Zero(1), 0.02f, 10)
                  .rows()
                  .empty());
  EXPECT_TRUE(ViewPointSelectorWithVoxelHash::Run(Eigen::MatrixXf::Zero(2, 3),
                                                  Eigen::VectorXi::Zero(2), 0.0f, 10)
                  .rows()
                  .empty());
}

}  // namespace phase::core::geometry

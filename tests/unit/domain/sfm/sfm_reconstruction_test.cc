#include "domain/sfm/sfm_reconstruction.h"

#include <gtest/gtest.h>

namespace phase::domain::sfm {

static SfmReconstruction TwoImageReconstruction() {
  SfmReconstruction reconstruction;
  reconstruction.cameras().resize(1);
  reconstruction.set_image_ids({1, 2});
  reconstruction.set_image_names({"a.jpg", "b.jpg"});
  reconstruction.set_image_camera_indices({0, 0});
  reconstruction.set_is_registered({1, 0});
  reconstruction.rotations_camera_from_world().assign(2, Eigen::Matrix3d::Identity());
  reconstruction.translations_camera_from_world().setZero(2, 3);
  reconstruction.point_positions().setZero(1, 3);
  reconstruction.tracks().set_image_indices({0, 1});
  reconstruction.tracks().set_feature_indices({3, 4});
  reconstruction.tracks().positions().setZero(2, 2);
  reconstruction.tracks().set_track_offsets({0, 2});
  return reconstruction;
}

TEST(SfmReconstructionTest, StartsEmptyAndValid) {
  const SfmReconstruction reconstruction;
  EXPECT_TRUE(reconstruction.IsValid());
  EXPECT_EQ(reconstruction.ImageCount(), 0u);
  EXPECT_EQ(reconstruction.RegisteredImageCount(), 0u);
  EXPECT_EQ(reconstruction.PointCount(), 0u);
}

TEST(SfmReconstructionTest, CountsImagesRegisteredImagesAndPoints) {
  const SfmReconstruction reconstruction = TwoImageReconstruction();
  EXPECT_TRUE(reconstruction.IsValid());
  EXPECT_EQ(reconstruction.ImageCount(), 2u);
  EXPECT_EQ(reconstruction.RegisteredImageCount(), 1u);
  EXPECT_EQ(reconstruction.PointCount(), 1u);
  EXPECT_EQ(reconstruction.image_ids()[1], 2u);
  EXPECT_EQ(reconstruction.image_names()[0], "a.jpg");
}

TEST(SfmReconstructionTest, RejectsImageColumnsOfDifferentLengths) {
  SfmReconstruction reconstruction = TwoImageReconstruction();
  reconstruction.rotations_camera_from_world().pop_back();
  EXPECT_FALSE(reconstruction.IsValid());
  reconstruction = TwoImageReconstruction();
  reconstruction.translations_camera_from_world().setZero(3, 3);
  EXPECT_FALSE(reconstruction.IsValid());
  reconstruction = TwoImageReconstruction();
  reconstruction.is_registered().push_back(1);
  EXPECT_FALSE(reconstruction.IsValid());
}

TEST(SfmReconstructionTest, RejectsIndicesOutsideItsLists) {
  SfmReconstruction reconstruction = TwoImageReconstruction();
  reconstruction.image_camera_indices()[1] = 1;
  EXPECT_FALSE(reconstruction.IsValid());
  reconstruction = TwoImageReconstruction();
  reconstruction.tracks().image_indices()[0] = 2;
  EXPECT_FALSE(reconstruction.IsValid());
}

TEST(SfmReconstructionTest, RejectsAPointCountThatDiffersFromTheTrackCount) {
  SfmReconstruction reconstruction = TwoImageReconstruction();
  reconstruction.point_positions().setZero(2, 3);
  EXPECT_FALSE(reconstruction.IsValid());
}

TEST(SfmReconstructionTest, KeepsPointColorsAndErrors) {
  SfmReconstruction reconstruction = TwoImageReconstruction();
  EXPECT_EQ(reconstruction.point_colors().rows(), 0);
  EXPECT_EQ(reconstruction.point_errors().size(), 0);
  reconstruction.point_colors().setConstant(1, 3, 200);
  reconstruction.set_point_errors(Eigen::VectorXd::Constant(1, 0.75));
  EXPECT_EQ(reconstruction.point_colors()(0, 2), 200);
  EXPECT_EQ(reconstruction.point_errors()(0), 0.75);
  EXPECT_TRUE(reconstruction.IsValid());
}

}  // namespace phase::domain::sfm

#include "core/module/reconstruction/view_loading/view_loading_result.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

namespace phase::core::module {

TEST(ViewLoadingResultTest, StartsWithoutFailureAndWithoutATrajectoryPart) {
  const ViewLoadingResult result;
  EXPECT_TRUE(result.views().empty());
  EXPECT_TRUE(result.image_names().empty());
  EXPECT_TRUE(result.skipped_images().empty());
  EXPECT_EQ(result.image_loading().failure(), OptimizationViewLoadingFailure::kNone);
  EXPECT_EQ(result.image_loading().undistorted_view_count(), 0u);
  EXPECT_FALSE(result.trajectory().has_value());
}

TEST(ViewLoadingResultTest, TheTrajectoryPartCarriesItsOwnFailureAndModel) {
  ViewLoadingResult result;
  result.trajectory().emplace();
  EXPECT_EQ(result.trajectory()->failure(), TrajectoryViewLoadingFailure::kNone);
  EXPECT_EQ(result.trajectory()->model(), nullptr);
  EXPECT_FALSE(result.trajectory()->used_depth());
  result.trajectory()->set_model(std::make_shared<domain::frame::SparseModel>());
  result.trajectory()->set_failure(TrajectoryViewLoadingFailure::kUnusableInput);
  EXPECT_EQ(result.image_loading().failure(), OptimizationViewLoadingFailure::kNone);
  EXPECT_TRUE(result.trajectory()->model()->IsValid());
}

TEST(SkippedViewImageTest, StartsAsAMissingFileOfTheFirstCamera) {
  const SkippedViewImage skipped;
  EXPECT_TRUE(skipped.name().empty());
  EXPECT_EQ(skipped.reason(), ViewImageSkipReason::kMissingFile);
  EXPECT_EQ(skipped.camera_id(), 0u);
}

TEST(SkippedViewImageTest, KeepsTheFieldsItIsGiven) {
  SkippedViewImage skipped;
  skipped.set_name("a.png");
  skipped.set_reason(ViewImageSkipReason::kSizeMismatch);
  skipped.set_camera_id(3);
  EXPECT_EQ(skipped.name(), "a.png");
  EXPECT_EQ(skipped.reason(), ViewImageSkipReason::kSizeMismatch);
  EXPECT_EQ(skipped.camera_id(), 3u);
}

TEST(UndistortedViewCameraTest, KeepsTheFieldsItIsGiven) {
  const UndistortedViewCamera defaults;
  EXPECT_EQ(defaults.camera_id(), 0u);
  EXPECT_EQ(defaults.intrinsics().focal_scale(), 1.0);
  geometry::UndistortedPinholeIntrinsics intrinsics;
  intrinsics.set_focal_scale(0.75);
  UndistortedViewCamera camera;
  camera.set_camera_id(2);
  camera.set_intrinsics(intrinsics);
  EXPECT_EQ(camera.camera_id(), 2u);
  EXPECT_EQ(camera.intrinsics().focal_scale(), 0.75);
  camera.intrinsics().set_horizontal_fov(1.0);
  EXPECT_EQ(camera.intrinsics().horizontal_fov(), 1.0);
}

TEST(ImageViewLoadingTest, KeepsTheFieldsItIsGiven) {
  const ImageViewLoading defaults;
  EXPECT_TRUE(defaults.undistorted_cameras().empty());
  EXPECT_EQ(defaults.cached_view_count(), 0u);
  UndistortedViewCamera camera;
  camera.set_camera_id(1);
  ImageViewLoading loading;
  loading.set_undistorted_cameras({camera});
  loading.set_undistorted_view_count(4);
  loading.set_cached_view_count(2);
  loading.set_failure(OptimizationViewLoadingFailure::kNegativeMaxLongSide);
  ASSERT_EQ(loading.undistorted_cameras().size(), 1u);
  EXPECT_EQ(loading.undistorted_cameras()[0].camera_id(), 1u);
  EXPECT_EQ(loading.undistorted_view_count(), 4u);
  EXPECT_EQ(loading.cached_view_count(), 2u);
  EXPECT_EQ(loading.failure(), OptimizationViewLoadingFailure::kNegativeMaxLongSide);
  loading.undistorted_cameras().clear();
  EXPECT_TRUE(loading.undistorted_cameras().empty());
}

TEST(TrajectoryViewLoadingTest, KeepsTheFieldsItIsGiven) {
  const std::shared_ptr<domain::frame::SparseModel> model =
      std::make_shared<domain::frame::SparseModel>();
  geometry::TrajectoryFrameMatchResult matching;
  matching.matches().resize(2);
  TrajectoryViewLoading loading;
  loading.set_model(model);
  loading.set_matching(matching);
  loading.set_used_depth(true);
  loading.set_failure(TrajectoryViewLoadingFailure::kInvalidInput);
  loading.set_failure_message("bad input");
  EXPECT_EQ(loading.model(), model);
  EXPECT_EQ(loading.matching().matches().size(), 2u);
  EXPECT_TRUE(loading.used_depth());
  EXPECT_EQ(loading.failure(), TrajectoryViewLoadingFailure::kInvalidInput);
  EXPECT_EQ(loading.failure_message(), "bad input");
  loading.matching().matches().clear();
  EXPECT_TRUE(loading.matching().matches().empty());
}

TEST(ViewLoadingResultTest, KeepsTheFieldsItIsGiven) {
  SkippedViewImage skipped;
  skipped.set_name("b.png");
  ImageViewLoading image_loading;
  image_loading.set_cached_view_count(1);
  TrajectoryViewLoading trajectory;
  trajectory.set_used_depth(true);
  ViewLoadingResult result;
  result.set_views(std::vector<domain::frame::OptimizationView>(2));
  result.set_image_names({"a.png", "c.png"});
  result.set_skipped_images({skipped});
  result.set_image_loading(image_loading);
  result.set_trajectory(trajectory);
  EXPECT_EQ(result.views().size(), 2u);
  EXPECT_EQ(result.image_names(), (std::vector<std::string>{"a.png", "c.png"}));
  ASSERT_EQ(result.skipped_images().size(), 1u);
  EXPECT_EQ(result.skipped_images()[0].name(), "b.png");
  EXPECT_EQ(result.image_loading().cached_view_count(), 1u);
  ASSERT_TRUE(result.trajectory().has_value());
  EXPECT_TRUE(result.trajectory()->used_depth());
}

}  // namespace phase::core::module

#include "core/module/reconstruction/view_loading/view_image_loading_state.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <map>
#include <memory>
#include <vector>

namespace phase::core::module {

TEST(CameraUndistortionTest, StartsWithoutAMapOrKey) {
  const CameraUndistortion undistortion;
  EXPECT_EQ(undistortion.intrinsics().focal_scale(), 1.0);
  EXPECT_EQ(undistortion.map(), nullptr);
  EXPECT_TRUE(undistortion.key().empty());
}

TEST(CameraUndistortionTest, KeepsTheFieldsItIsGiven) {
  geometry::UndistortedPinholeIntrinsics intrinsics;
  intrinsics.set_focal_scale(0.75);
  const std::shared_ptr<const geometry::UndistortionMap> map =
      std::make_shared<geometry::UndistortionMap>();
  CameraUndistortion undistortion;
  undistortion.set_intrinsics(intrinsics);
  undistortion.set_map(map);
  undistortion.set_key("camera 1");
  EXPECT_EQ(undistortion.intrinsics().focal_scale(), 0.75);
  EXPECT_EQ(undistortion.map(), map);
  EXPECT_EQ(undistortion.key(), "camera 1");
  undistortion.intrinsics().set_valid_focal_scale(0.5);
  EXPECT_EQ(undistortion.intrinsics().valid_focal_scale(), 0.5);
}

TEST(ViewImagePlanTest, StartsWithoutAnImageOrSkipReason) {
  const ViewImagePlan plan;
  EXPECT_EQ(plan.image(), nullptr);
  EXPECT_FALSE(plan.skip_reason().has_value());
  EXPECT_EQ(plan.camera().width(), 0);
  EXPECT_EQ(plan.sparse_camera(), nullptr);
  EXPECT_EQ(plan.undistortion(), nullptr);
  EXPECT_EQ(plan.stored_source(), nullptr);
}

TEST(ViewImagePlanTest, KeepsTheFieldsItIsGiven) {
  const domain::frame::SparseImage image;
  const domain::frame::SparseCamera sparse_camera;
  const CameraUndistortion undistortion;
  domain::frame::PinholeCamera camera;
  camera.set_width(32);
  ViewImagePlan plan;
  plan.set_image(&image);
  plan.set_skip_reason(ViewImageSkipReason::kMissingFile);
  plan.set_camera(camera);
  plan.set_sparse_camera(&sparse_camera);
  plan.set_undistortion(&undistortion);
  const std::shared_ptr<const domain::frame::ViewImageSource> source =
      std::make_shared<const domain::frame::ViewImageSource>();
  plan.set_stored_source(source);
  EXPECT_EQ(plan.image(), &image);
  EXPECT_EQ(plan.skip_reason(), ViewImageSkipReason::kMissingFile);
  EXPECT_EQ(plan.camera().width(), 32);
  EXPECT_EQ(plan.sparse_camera(), &sparse_camera);
  EXPECT_EQ(plan.undistortion(), &undistortion);
  EXPECT_EQ(plan.stored_source(), source);
  plan.camera().set_height(24);
  EXPECT_EQ(plan.camera().height(), 24);
}

TEST(ViewImageOutcomeTest, StartsWithoutASkipReasonAndNotUndistorted) {
  const ViewImageOutcome outcome;
  EXPECT_FALSE(outcome.skip_reason().has_value());
  EXPECT_EQ(outcome.view().image().width(), 0);
  EXPECT_FALSE(outcome.is_undistorted());
  EXPECT_FALSE(outcome.is_cached());
}

TEST(ViewImageOutcomeTest, KeepsTheFieldsItIsGiven) {
  domain::frame::OptimizationView view;
  view.camera().set_width(16);
  ViewImageOutcome outcome;
  outcome.set_skip_reason(ViewImageSkipReason::kUnreadableFile);
  outcome.set_view(view);
  outcome.set_is_undistorted(true);
  outcome.set_is_cached(true);
  EXPECT_EQ(outcome.skip_reason(), ViewImageSkipReason::kUnreadableFile);
  EXPECT_EQ(outcome.view().camera().width(), 16);
  EXPECT_TRUE(outcome.is_undistorted());
  EXPECT_TRUE(outcome.is_cached());
  outcome.view().camera().set_height(12);
  EXPECT_EQ(outcome.view().camera().height(), 12);
}

TEST(ViewImageLoadingStateTest, StartsEmpty) {
  const ViewImageLoadingState state;
  EXPECT_TRUE(state.undistortions().empty());
  EXPECT_TRUE(state.plans().empty());
  EXPECT_TRUE(state.outcomes().empty());
}

TEST(ViewImageLoadingStateTest, KeepsTheFieldsItIsGiven) {
  CameraUndistortion undistortion;
  undistortion.set_key("camera 1");
  ViewImageLoadingState state;
  state.set_undistortions({{1, undistortion}});
  state.set_plans(std::vector<ViewImagePlan>(2));
  state.set_outcomes(std::vector<ViewImageOutcome>(3));
  ASSERT_EQ(state.undistortions().size(), 1u);
  EXPECT_EQ(state.undistortions().at(1).key(), "camera 1");
  EXPECT_EQ(state.plans().size(), 2u);
  EXPECT_EQ(state.outcomes().size(), 3u);
  state.plans().emplace_back();
  state.outcomes().clear();
  state.undistortions()[2].set_key("camera 2");
  EXPECT_EQ(state.plans().size(), 3u);
  EXPECT_TRUE(state.outcomes().empty());
  EXPECT_EQ(state.undistortions().at(2).key(), "camera 2");
}

}  // namespace phase::core::module

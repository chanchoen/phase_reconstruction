#include "core/module/reconstruction/view_loading/view_image_planner.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/geometry/image/undistorted_view_key_calculator.h"
#include "core/module/reconstruction/view_loading/optimization_view_loading_options.h"
#include "core/module/reconstruction/view_loading/view_image_loading_state.h"
#include "core/module/reconstruction/view_loading/view_loading_result.h"
#include "domain/frame/sparse_model.h"
#include "view_image_test_support.h"

namespace phase::core::module {

using test_support::ViewImageFixture;

TEST(ViewImagePlannerTest, PlansEveryImageInModelOrderWithItsSkipReason) {
  cache::ViewImageCache cache;
  const std::shared_ptr<const domain::frame::ViewImageSource> good =
      test_support::StoreShadedImage(cache, 10);
  domain::frame::SparseModel model;
  model.cameras().emplace(1, test_support::MakePinholeSparseCamera(1));
  model.cameras().emplace(2, test_support::MakeFisheyeSparseCamera(2));
  model.set_images({test_support::MakeSparseImage(1, 1, "good.png"),
                    test_support::MakeSparseImage(2, 1, "missing.png"),
                    test_support::MakeSparseImage(3, 1, "../outside.png"),
                    test_support::MakeSparseImage(4, 9, "orphan.png"),
                    test_support::MakeSparseImage(5, 2, "fish.png")});
  OptimizationViewLoadingOptions options;
  options.set_undistort(UndistortionMode::kOff);
  options.set_stored_images({{"good.png", good},
                             {"fish.png", test_support::StoreShadedImage(cache, 20)},
                             {"orphan.png", test_support::StoreShadedImage(cache, 30)}});

  ViewLoadingResult result;
  ViewImageLoadingState state;
  ViewImagePlanner::Run(model, options, &result, &state);

  ASSERT_EQ(state.plans().size(), model.images().size());
  for (std::size_t index = 0; index < state.plans().size(); ++index) {
    EXPECT_EQ(state.plans()[index].image(), &model.images()[index]) << index;
  }
  EXPECT_FALSE(state.plans()[0].skip_reason().has_value());
  EXPECT_EQ(state.plans()[0].stored_source(), good);
  EXPECT_EQ(state.plans()[0].sparse_camera(), &model.cameras().at(1));
  EXPECT_EQ(state.plans()[0].undistortion(), nullptr);
  EXPECT_EQ(state.plans()[0].camera().width(), ViewImageFixture::kWidth_);
  EXPECT_FLOAT_EQ(state.plans()[0].camera().fx(),
                  static_cast<float>(ViewImageFixture::kFocalLength_));
  EXPECT_EQ(state.plans()[1].skip_reason(), ViewImageSkipReason::kMissingFile);
  EXPECT_EQ(state.plans()[2].skip_reason(), ViewImageSkipReason::kInvalidName);
  EXPECT_EQ(state.plans()[3].skip_reason(), ViewImageSkipReason::kUnsupportedCameraModel);
  EXPECT_EQ(state.plans()[4].skip_reason(), ViewImageSkipReason::kDistortedCamera);
  EXPECT_TRUE(state.undistortions().empty());
  EXPECT_TRUE(result.image_loading().undistorted_cameras().empty());
  EXPECT_TRUE(state.outcomes().empty());
}

TEST(ViewImagePlannerTest, DistortedImagesOfOneCameraShareOneUndistortion) {
  cache::ViewImageCache cache;
  domain::frame::SparseModel model;
  model.cameras().emplace(1, test_support::MakeFisheyeSparseCamera(1));
  model.set_images(
      {test_support::MakeSparseImage(1, 1, "a.png"), test_support::MakeSparseImage(2, 1, "b.png")});
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(32);
  options.set_stored_images({{"a.png", test_support::StoreShadedImage(cache, 10)},
                             {"b.png", test_support::StoreShadedImage(cache, 20)}});

  ViewLoadingResult result;
  ViewImageLoadingState state;
  ViewImagePlanner::Run(model, options, &result, &state);

  ASSERT_EQ(state.plans().size(), 2u);
  ASSERT_EQ(state.undistortions().size(), 1u);
  const CameraUndistortion& undistortion = state.undistortions().at(1);
  ASSERT_NE(undistortion.map(), nullptr);
  ASSERT_EQ(result.image_loading().undistorted_cameras().size(), 1u);
  EXPECT_EQ(result.image_loading().undistorted_cameras()[0].camera_id(), 1u);
  EXPECT_EQ(undistortion.key(), geometry::UndistortedViewKeyCalculator::Run(
                                    model.cameras().at(1), undistortion.intrinsics(), 32));
  for (const auto& plan : state.plans()) {
    EXPECT_FALSE(plan.skip_reason().has_value());
    EXPECT_EQ(plan.undistortion(), &undistortion);
    EXPECT_EQ(plan.camera().width(), undistortion.intrinsics().camera().width());
    EXPECT_FLOAT_EQ(plan.camera().fx(), undistortion.intrinsics().camera().fx());
    EXPECT_FLOAT_EQ(plan.camera().translation_camera_from_world().z(), 2.0f);
  }
}

TEST(ViewImagePlannerTest, ALensThatCannotBeUndistortedIsSkippedAndNotReported) {
  cache::ViewImageCache cache;
  domain::frame::SparseModel model;
  model.cameras().emplace(
      1, test_support::MakeFisheyeSparseCamera(1, ViewImageFixture::kUnusableFisheyePrincipalX_));
  model.set_images({test_support::MakeSparseImage(1, 1, "fish.png")});

  OptimizationViewLoadingOptions options;
  options.set_stored_images({{"fish.png", test_support::StoreShadedImage(cache, 10)}});
  ViewLoadingResult result;
  ViewImageLoadingState state;
  ViewImagePlanner::Run(model, options, &result, &state);

  ASSERT_EQ(state.plans().size(), 1u);
  EXPECT_EQ(state.plans()[0].skip_reason(), ViewImageSkipReason::kUndistortionFailed);
  EXPECT_EQ(state.plans()[0].undistortion(), nullptr);
  EXPECT_TRUE(result.image_loading().undistorted_cameras().empty());
}

}  // namespace phase::core::module

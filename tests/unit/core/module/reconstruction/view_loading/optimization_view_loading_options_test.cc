#include "core/module/reconstruction/view_loading/optimization_view_loading_options.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>

namespace phase::core::module {

TEST(OptimizationViewLoadingOptionsTest, DefaultsUndistortAtTheDefaultLongSideWithoutAStore) {
  const OptimizationViewLoadingOptions options;
  EXPECT_EQ(options.max_long_side(), OptimizationViewLoadingOptions::kDefaultMaxLongSide_);
  EXPECT_EQ(options.undistort(), UndistortionMode::kAuto);
  EXPECT_TRUE(options.stored_images().empty());
  EXPECT_EQ(options.view_image_cache(), nullptr);
}

TEST(OptimizationViewLoadingOptionsTest, KeepsTheFieldsItIsGiven) {
  const std::shared_ptr<cache::ViewImageCache> view_image_cache =
      std::make_shared<cache::ViewImageCache>();
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(640);
  options.set_undistort(UndistortionMode::kOff);
  options.set_stored_images({{"a.jpg", nullptr}});
  options.set_view_image_cache(view_image_cache);
  EXPECT_EQ(options.max_long_side(), 640);
  EXPECT_EQ(options.undistort(), UndistortionMode::kOff);
  EXPECT_EQ(options.stored_images().count("a.jpg"), 1u);
  EXPECT_EQ(options.view_image_cache(), view_image_cache);
}

}  // namespace phase::core::module

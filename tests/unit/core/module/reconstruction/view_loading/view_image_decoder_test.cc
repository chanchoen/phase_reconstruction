#include "core/module/reconstruction/view_loading/view_image_decoder.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>

#include "core/cache/view_image_cache.h"
#include "core/geometry/image/rgb_image_downsample_calculator_with_area_average.h"
#include "core/module/reconstruction/view_loading/optimization_view_loading_options.h"
#include "core/module/reconstruction/view_loading/view_image_loading_state.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/sparse_model.h"
#include "domain/frame/view_image_source.h"
#include "view_image_test_support.h"

namespace phase::core::module {

using test_support::ViewImageFixture;

struct DecodedViewSize {
  static constexpr int kLongSide_ = 32;
  static constexpr int kShortSide_ = 24;
  static constexpr std::size_t kCacheBudgetBytes_ = 1 << 20;
};

TEST(ViewImageDecoderTest, DecodesAPinholeViewDownscaledToTheLongSide) {
  const std::shared_ptr<cache::ViewImageCache> cache =
      std::make_shared<cache::ViewImageCache>(DecodedViewSize::kCacheBudgetBytes_);
  const domain::frame::SparseCamera sparse_camera = test_support::MakePinholeSparseCamera(1);
  const domain::frame::SparseImage image = test_support::MakeSparseImage(1, 1, "a.png");
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(DecodedViewSize::kLongSide_);
  options.set_view_image_cache(cache);

  const ViewImageOutcome outcome =
      ViewImageDecoder::Run(test_support::MakePinholePlan(
                                sparse_camera, image, test_support::StoreShadedImage(*cache, 10)),
                            options);

  EXPECT_FALSE(outcome.skip_reason().has_value());
  EXPECT_FALSE(outcome.is_undistorted());
  EXPECT_EQ(outcome.view().camera().width(), DecodedViewSize::kLongSide_);
  EXPECT_EQ(outcome.view().camera().height(), DecodedViewSize::kShortSide_);
  EXPECT_FLOAT_EQ(outcome.view().camera().fx(),
                  static_cast<float>(ViewImageFixture::kFocalLength_ * 0.5));
  const std::shared_ptr<const domain::frame::RgbImage> codes =
      cache->ReadCodes(outcome.view().image());
  ASSERT_NE(codes, nullptr);
  const std::shared_ptr<const domain::frame::RgbImage> expected =
      geometry::RgbImageDownsampleCalculatorWithAreaAverage::Run(
          std::make_shared<const domain::frame::RgbImage>(test_support::MakeShadedImage(
              ViewImageFixture::kWidth_, ViewImageFixture::kHeight_, 10)),
          DecodedViewSize::kLongSide_);
  ASSERT_NE(expected, nullptr);
  EXPECT_EQ(codes->pixels(), expected->pixels());
}

TEST(ViewImageDecoderTest, MissingAndMismatchedImagesGiveTheirSkipReasons) {
  const std::shared_ptr<cache::ViewImageCache> cache =
      std::make_shared<cache::ViewImageCache>(DecodedViewSize::kCacheBudgetBytes_);
  const domain::frame::SparseCamera sparse_camera = test_support::MakePinholeSparseCamera(1);
  const domain::frame::SparseImage image = test_support::MakeSparseImage(1, 1, "x.png");
  OptimizationViewLoadingOptions options;
  options.set_view_image_cache(cache);

  EXPECT_EQ(
      ViewImageDecoder::Run(test_support::MakePinholePlan(sparse_camera, image, nullptr), options)
          .skip_reason(),
      ViewImageSkipReason::kUnreadableFile);
  const ViewImageOutcome small = ViewImageDecoder::Run(
      test_support::MakePinholePlan(
          sparse_camera, image,
          test_support::StoreShadedImage(*cache, 10, ViewImageFixture::kWidth_ / 2,
                                         ViewImageFixture::kHeight_ / 2)),
      options);
  EXPECT_EQ(small.skip_reason(), ViewImageSkipReason::kSizeMismatch);
  EXPECT_EQ(small.view().image().width(), 0);
}

TEST(ViewImageDecoderTest, AViewWhosePixelsAreThePhotosSharesThePhotoOfTheStore) {
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(0);
  options.set_view_image_cache(
      std::make_shared<cache::ViewImageCache>(DecodedViewSize::kCacheBudgetBytes_));
  const domain::frame::SparseCamera sparse_camera = test_support::MakePinholeSparseCamera(1);
  const domain::frame::SparseImage image = test_support::MakeSparseImage(1, 1, "a.png");
  const std::shared_ptr<const domain::frame::ViewImageSource> photo =
      test_support::StoreShadedImage(*options.view_image_cache(), 10);

  const ViewImageOutcome outcome =
      ViewImageDecoder::Run(test_support::MakePinholePlan(sparse_camera, image, photo), options);

  EXPECT_FALSE(outcome.skip_reason().has_value());
  EXPECT_EQ(outcome.view().image().codes(), nullptr);
  EXPECT_EQ(outcome.view().image().source(), photo);
  EXPECT_EQ(outcome.view().image().width(), ViewImageFixture::kWidth_);
  EXPECT_EQ(options.view_image_cache()->entry_count(), 1u) << "the photo is not stored twice";
}

TEST(ViewImageDecoderTest, AViewMadeSmallerThanThePhotoIsItsOwnImageInTheStore) {
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(ViewImageFixture::kWidth_ / 2);
  options.set_view_image_cache(
      std::make_shared<cache::ViewImageCache>(DecodedViewSize::kCacheBudgetBytes_));
  const domain::frame::SparseCamera sparse_camera = test_support::MakePinholeSparseCamera(1);
  const domain::frame::SparseImage image = test_support::MakeSparseImage(1, 1, "a.png");
  const std::shared_ptr<const domain::frame::ViewImageSource> photo =
      test_support::StoreShadedImage(*options.view_image_cache(), 10);

  const ViewImageOutcome outcome =
      ViewImageDecoder::Run(test_support::MakePinholePlan(sparse_camera, image, photo), options);

  EXPECT_FALSE(outcome.skip_reason().has_value());
  ASSERT_NE(outcome.view().image().source(), nullptr);
  EXPECT_NE(outcome.view().image().source(), photo);
  EXPECT_LT(outcome.view().image().width(), ViewImageFixture::kWidth_);
  EXPECT_EQ(options.view_image_cache()->entry_count(), 2u) << "the photo and the smaller view";
}

TEST(ViewImageDecoderTest, AnUndistortedViewGoesIntoTheStoreAndNoFileIsWritten) {
  const test_support::ScopedTempDirectory directory;
  const std::shared_ptr<cache::ViewImageCache> cache = std::make_shared<cache::ViewImageCache>();
  cache->set_spill_directory(directory.path());
  const domain::frame::SparseCamera sparse_camera = test_support::MakeFisheyeSparseCamera(1);
  const domain::frame::SparseImage image = test_support::MakeSparseImage(1, 1, "fish.png");
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(0);
  options.set_view_image_cache(cache);
  const std::optional<CameraUndistortion> undistortion =
      test_support::MakeCameraUndistortion(sparse_camera, image, options.max_long_side());
  ASSERT_TRUE(undistortion.has_value());
  const ViewImagePlan plan = test_support::MakeUndistortedPlan(
      sparse_camera, image, *undistortion, test_support::StoreShadedImage(*cache, 40));

  const ViewImageOutcome in_store = ViewImageDecoder::Run(plan, options);

  ASSERT_FALSE(in_store.skip_reason().has_value());
  EXPECT_TRUE(in_store.is_undistorted());
  ASSERT_NE(in_store.view().image().source(), nullptr);
  EXPECT_EQ(in_store.view().image().source()->kind(),
            domain::frame::ViewImageSourceKind::kStoredImage);
  EXPECT_NE(cache->Read(in_store.view().image().source()), nullptr);
  EXPECT_EQ(in_store.view().camera().width(), undistortion->intrinsics().camera().width());
  EXPECT_EQ(std::distance(std::filesystem::directory_iterator(directory.path()),
                          std::filesystem::directory_iterator()),
            0)
      << "the store keeps both images in memory";
}

}  // namespace phase::core::module

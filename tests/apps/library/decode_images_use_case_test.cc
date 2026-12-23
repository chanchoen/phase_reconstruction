#include "apps/library/decode_images_use_case.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/ports/common/null_progress_reporter.h"
#include "test_support/recording_progress_reporter.h"
#include "tests/apps/library/point_cloud_reconstruction_test_support.h"

namespace phase::apps::library {

static std::optional<DecodedImage> DecodeSmallImage(std::size_t) {
  return test_support::MakeGrayImage(32, 16);
}

static std::optional<DecodedImage> DecodeOnlyTheFifthImage(std::size_t index) {
  DecodedImage image = test_support::MakeGrayImage(32, 16);
  switch (index) {
    case 0:
      return std::nullopt;
    case 1:
      image.pixels().resize(32 * 16);
      return image;
    case 2:
      return test_support::MakeGrayImage(0, 0);
    case 3:
      throw std::runtime_error("The decoder failed.");
    default:
      return image;
  }
}

TEST(DecodeImagesUseCaseTest, KeepsTheOrderAndNamesEachImageByItsIndex) {
  core::cache::ViewImageCache cache(1 << 20);
  const test_support::FakeImageSequence images({"b.jpg", "a.jpg", "a.jpg"}, [](std::size_t index) {
    return test_support::MakeGrayImage(32 * (index + 1), 16);
  });
  const std::optional<domain::frame::CaptureSet> frames = DecodeImagesUseCase::Run(
      images, cache, std::make_shared<core::ports::NullProgressReporter>(), {});

  ASSERT_TRUE(frames.has_value());
  EXPECT_EQ(frames->image_names(), (std::vector<std::string>{"0_b.jpg", "1_a.jpg", "2_a.jpg"}));
  ASSERT_EQ(frames->views().size(), 3u);
  EXPECT_EQ(frames->views()[0].image().source()->width(), 32);
  EXPECT_EQ(frames->views()[2].image().source()->width(), 96);
}

TEST(DecodeImagesUseCaseTest, ReducesALargeImageToTheStoredSize) {
  core::cache::ViewImageCache cache(1 << 20);
  const test_support::FakeImageSequence images(
      {"large.jpg"}, [](std::size_t) { return test_support::MakeGrayImage(1600, 800); });
  const std::optional<domain::frame::CaptureSet> frames = DecodeImagesUseCase::Run(
      images, cache, std::make_shared<core::ports::NullProgressReporter>(), {});

  ASSERT_TRUE(frames.has_value());
  ASSERT_EQ(frames->views().size(), 1u);
  const std::shared_ptr<const domain::frame::ViewImageSource>& source =
      frames->views()[0].image().source();
  EXPECT_EQ(source->width(), 800);
  EXPECT_EQ(source->height(), 400);
  EXPECT_EQ(source->decoded_width(), 1600);
  EXPECT_EQ(source->decoded_height(), 800);
  EXPECT_EQ(source->orientation(), 1);
}

TEST(DecodeImagesUseCaseTest, LeavesOutTheImagesThatCannotBeDecoded) {
  core::cache::ViewImageCache cache(1 << 20);
  const test_support::FakeImageSequence images({"a", "b", "c", "d", "e"}, DecodeOnlyTheFifthImage);
  const std::shared_ptr<phase::test_support::RecordingProgressReporter> progress =
      std::make_shared<phase::test_support::RecordingProgressReporter>();
  const std::optional<domain::frame::CaptureSet> frames =
      DecodeImagesUseCase::Run(images, cache, progress, {});

  ASSERT_TRUE(frames.has_value());
  EXPECT_EQ(frames->image_names(), (std::vector<std::string>{"4_e"}));
  EXPECT_EQ(images.decode_count(), 5u);
  EXPECT_EQ(progress->latest(), 1.0f);
}

TEST(DecodeImagesUseCaseTest, DecodesNothingWhenStopped) {
  core::cache::ViewImageCache cache(1 << 20);
  std::stop_source stop;
  stop.request_stop();
  const test_support::FakeImageSequence images({"a", "b"}, DecodeSmallImage);
  EXPECT_FALSE(DecodeImagesUseCase::Run(images, cache,
                                        std::make_shared<core::ports::NullProgressReporter>(),
                                        stop.get_token())
                   .has_value());
  EXPECT_EQ(images.decode_count(), 0u);
}

TEST(DecodeImagesUseCaseTest, StopsBetweenChunksOfImages) {
  core::cache::ViewImageCache cache(1 << 20);
  std::stop_source stop;
  const test_support::FakeImageSequence images(std::vector<std::string>(100, "a"),
                                               [&stop](std::size_t index) {
                                                 stop.request_stop();
                                                 return DecodeSmallImage(index);
                                               });
  EXPECT_FALSE(DecodeImagesUseCase::Run(images, cache,
                                        std::make_shared<core::ports::NullProgressReporter>(),
                                        stop.get_token())
                   .has_value());
  EXPECT_LT(images.decode_count(), images.size());
}

#if defined(_WIN32)
TEST(DecodeImagesUseCaseTest, RefusesANameThatIsNotUtf8OnWindows) {
  core::cache::ViewImageCache cache(1 << 20);
  const test_support::FakeImageSequence images({"a.jpg", "\xFF\xFE.jpg"}, DecodeSmallImage);
  EXPECT_THROW(DecodeImagesUseCase::Run(images, cache,
                                        std::make_shared<core::ports::NullProgressReporter>(), {}),
               std::runtime_error);
  EXPECT_EQ(images.decode_count(), 0u);
}
#endif

}  // namespace phase::apps::library

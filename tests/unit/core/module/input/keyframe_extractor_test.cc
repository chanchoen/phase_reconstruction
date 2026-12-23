#include "core/module/input/keyframe_extractor.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <random>
#include <stop_token>
#include <string>
#include <utility>
#include <vector>

#include "core/io/image/image_reader.h"
#include "core/io/image/image_writer.h"
#include "core/io/path/text_path_converter.h"
#include "test_support/fixed_video_frame_stream.h"
#include "test_support/keyframe_selection_test_support.h"

namespace phase::core::module {

using geometry::test_support::BoxBlur;
using geometry::test_support::MakeCheckerboard;
using geometry::test_support::ToRgbImage;
using ::phase::test_support::FixedVideoFrameStream;

static FixedVideoFrameStream StreamOf(const std::vector<domain::frame::RgbImage>& images) {
  std::vector<domain::frame::SourceFrame> frames;
  for (std::size_t index = 0; index < images.size(); ++index) {
    domain::frame::SourceFrame frame;
    frame.set_index(static_cast<int>(index));
    frame.set_timestamp(0.1 * static_cast<double>(index));
    frame.set_image(std::make_shared<const domain::frame::RgbImage>(images[index]));
    frames.push_back(std::move(frame));
  }
  return FixedVideoFrameStream(std::move(frames));
}

static std::vector<domain::frame::RgbImage> ToRgbImages(const std::vector<Eigen::MatrixXf>& grays) {
  std::vector<domain::frame::RgbImage> images;
  for (const auto& gray : grays) {
    images.push_back(ToRgbImage(gray));
  }
  return images;
}

static KeyframeExtractionResult Extract(FixedVideoFrameStream& source, cache::ViewImageCache& store,
                                        const KeyframeExtractionOptions& options = {}) {
  return KeyframeExtractor::Run(source, store, options, {});
}

static KeyframeExtractionResult Extract(FixedVideoFrameStream& source,
                                        const KeyframeExtractionOptions& options = {}) {
  cache::ViewImageCache store;
  return Extract(source, store, options);
}

static domain::frame::RgbImage MakeUniformRgbImage(std::uint8_t red, std::uint8_t green,
                                                   std::uint8_t blue) {
  domain::frame::RgbImage image;
  image.set_width(4);
  image.set_height(4);
  for (int pixel = 0; pixel < 16; ++pixel) {
    image.pixels().push_back(red);
    image.pixels().push_back(green);
    image.pixels().push_back(blue);
  }
  return image;
}

static Eigen::MatrixXf MakeNoisyFrame(const Eigen::MatrixXf& frame, std::mt19937& generator) {
  std::uniform_real_distribution<float> noise(-0.1f, 0.1f);
  Eigen::MatrixXf noisy = frame;
  for (Eigen::Index index = 0; index < noisy.size(); ++index) {
    noisy(index) += noise(generator);
  }
  return noisy;
}

static KeyframeExtractionResult RunWithFirstFrameAsOnlyKeyframe(
    const std::vector<domain::frame::RgbImage>& frames) {
  KeyframeExtractionOptions options;
  options.selection().set_sharpness_window(1);
  options.selection().set_min_difference(2.0f);
  options.selection().set_max_interval(1000);
  FixedVideoFrameStream source = StreamOf(frames);
  return Extract(source, options);
}

static std::vector<int> KeyframeIndices(const KeyframeExtractionResult& result) {
  std::vector<int> indices;
  for (const auto& keyframe : result.keyframes()) {
    indices.push_back(keyframe.record().index());
  }
  return indices;
}

TEST(KeyframeExtractorTest, SyntheticFramesYieldTheSharpFrameAfterEachSceneChange) {
  const Eigen::MatrixXf scene_a = MakeCheckerboard(96, 128, 8);
  const Eigen::MatrixXf scene_b = Eigen::MatrixXf::Ones(96, 128) - scene_a;
  const Eigen::MatrixXf scene_c = MakeCheckerboard(96, 128, 4);
  const std::vector<std::pair<const Eigen::MatrixXf*, bool>> sequence = {
      {&scene_a, true},  {&scene_a, false}, {&scene_a, true},  {&scene_a, false},
      {&scene_a, false}, {&scene_a, false}, {&scene_b, true},  {&scene_b, true},
      {&scene_b, false}, {&scene_b, false}, {&scene_b, false}, {&scene_b, false},
      {&scene_c, false}, {&scene_c, true},  {&scene_c, true},  {&scene_c, false}};
  std::vector<domain::frame::RgbImage> images;
  for (const auto& [scene, is_blurred] : sequence) {
    images.push_back(ToRgbImage(is_blurred ? BoxBlur(*scene, 2, 3) : *scene));
  }
  KeyframeExtractionOptions options;
  options.selection().set_min_difference(0.3f);
  options.selection().set_sharpness_window(3);
  options.selection().set_max_interval(100);
  FixedVideoFrameStream source = StreamOf(images);
  cache::ViewImageCache store;
  const KeyframeExtractionResult result = Extract(source, store, options);

  EXPECT_EQ(KeyframeIndices(result), (std::vector<int>{1, 8, 12}));
  ASSERT_EQ(result.frames().size(), sequence.size());
  EXPECT_FLOAT_EQ(result.frames()[0].difference_to_keyframe(), 1.0f);
  EXPECT_FLOAT_EQ(result.frames()[3].difference_to_keyframe(), 0.0f);
  EXPECT_GT(result.frames()[6].difference_to_keyframe(), 0.3f);
  EXPECT_NEAR(result.frames()[12].difference_to_keyframe(), 0.5f, 1e-6f);
  EXPECT_GT(result.frames()[1].sharpness(), 10.0f * result.frames()[0].sharpness());
  EXPECT_EQ(store.entry_count(), 3u) << "only keyframes are kept";
  for (const auto& keyframe : result.keyframes()) {
    const std::shared_ptr<const domain::frame::RgbImage> kept = store.Read(keyframe.image_source());
    ASSERT_NE(kept, nullptr);
    EXPECT_EQ(kept->pixels(), images[static_cast<std::size_t>(keyframe.record().index())].pixels());
  }
}

TEST(KeyframeExtractorTest, KeyframesGoIntoTheStoreUnchanged) {
  cache::ViewImageCache store;
  std::vector<Eigen::MatrixXf> frames(10, MakeCheckerboard(20, 30, 5));
  FixedVideoFrameStream source = StreamOf(ToRgbImages(frames));
  KeyframeExtractionOptions options;
  options.selection().set_sharpness_window(1);
  options.selection().set_max_interval(4);
  const KeyframeExtractionResult result = Extract(source, store, options);

  EXPECT_EQ(KeyframeIndices(result), (std::vector<int>{0, 4, 8}));
  ASSERT_EQ(result.keyframes().size(), 3u);
  EXPECT_DOUBLE_EQ(result.keyframes()[1].record().timestamp(), 0.4);
  const std::shared_ptr<const domain::frame::RgbImage> decoded =
      store.Read(result.keyframes()[2].image_source());
  ASSERT_NE(decoded, nullptr);
  EXPECT_EQ(decoded->pixels(), ToRgbImage(frames[8]).pixels());
}

TEST(KeyframeExtractorTest, IsDeterministic) {
  std::vector<Eigen::MatrixXf> frames;
  for (int frame = 0; frame < 40; ++frame) {
    const Eigen::MatrixXf moving = MakeCheckerboard(48, 64, 8, frame);
    frames.push_back(frame % 3 == 1 ? BoxBlur(moving, 1, 2) : moving);
  }
  FixedVideoFrameStream first_source = StreamOf(ToRgbImages(frames));
  FixedVideoFrameStream second_source = StreamOf(ToRgbImages(frames));
  const KeyframeExtractionResult first = Extract(first_source);
  const KeyframeExtractionResult second = Extract(second_source);
  EXPECT_EQ(KeyframeIndices(first), KeyframeIndices(second));
  EXPECT_GE(first.keyframes().size(), 3u);
  for (const auto& keyframe : first.keyframes()) {
    EXPECT_NE(keyframe.record().index() % 3, 1)
        << "blurred frame selected: " << keyframe.record().index();
  }
}

TEST(KeyframeExtractorTest, InvalidSelectionOptionsRefuseTheFirstFrame) {
  FixedVideoFrameStream source = StreamOf(ToRgbImages({MakeCheckerboard(8, 8, 2)}));
  KeyframeExtractionOptions options;
  options.selection().set_max_interval(0);
  const KeyframeExtractionResult invalid_selection = Extract(source, options);
  EXPECT_EQ(invalid_selection.failure(), KeyframeExtractionFailure::kInvalidSelectionOptions);
  EXPECT_EQ(invalid_selection.selection_failure(), geometry::KeyframeSelectionFailure::kCounts);
}

TEST(KeyframeExtractorTest, AStopEndsTheReadingBeforeTheNextFrame) {
  FixedVideoFrameStream source = StreamOf(ToRgbImages({MakeCheckerboard(8, 8, 2)}));
  cache::ViewImageCache store;
  std::stop_source stop;
  stop.request_stop();
  const KeyframeExtractionResult result =
      KeyframeExtractor::Run(source, store, KeyframeExtractionOptions(), stop.get_token());
  EXPECT_TRUE(result.frames().empty());
  EXPECT_TRUE(result.keyframes().empty());
}

TEST(KeyframeExtractorTest, AnEmptySourceGivesNoKeyframes) {
  FixedVideoFrameStream source = StreamOf({});
  const KeyframeExtractionResult result = Extract(source);
  EXPECT_TRUE(result.keyframes().empty());
  EXPECT_TRUE(result.frames().empty());
}

TEST(KeyframeExtractorTest, IdenticalFrameHasZeroDifferenceToTheKeyframe) {
  const Eigen::MatrixXf frame = MakeCheckerboard(120, 200, 8);
  const KeyframeExtractionResult result =
      RunWithFirstFrameAsOnlyKeyframe(ToRgbImages({frame, frame}));
  EXPECT_EQ(KeyframeIndices(result), (std::vector<int>{0}));
  ASSERT_EQ(result.frames().size(), 2u);
  EXPECT_EQ(result.frames()[1].difference_to_keyframe(), 0.0f);
}

TEST(KeyframeExtractorTest, InvertedBlackWhiteFrameHasDifferenceOneToTheKeyframe) {
  const Eigen::MatrixXf frame = MakeCheckerboard(320, 320, 16);
  const Eigen::MatrixXf inverted = Eigen::MatrixXf::Ones(320, 320) - frame;
  const KeyframeExtractionResult result =
      RunWithFirstFrameAsOnlyKeyframe(ToRgbImages({frame, inverted}));
  ASSERT_EQ(result.frames().size(), 2u);
  EXPECT_NEAR(result.frames()[1].difference_to_keyframe(), 1.0f, 1e-6f);
}

TEST(KeyframeExtractorTest, ShiftedFrameDifferenceLandsBetweenAndGrowsWithShift) {
  const KeyframeExtractionResult result = RunWithFirstFrameAsOnlyKeyframe(
      ToRgbImages({MakeCheckerboard(64, 96, 8), MakeCheckerboard(64, 96, 8, 2),
                   MakeCheckerboard(64, 96, 8, 4)}));
  ASSERT_EQ(result.frames().size(), 3u);
  EXPECT_NEAR(result.frames()[1].difference_to_keyframe(), 0.25f, 1e-6f);
  EXPECT_NEAR(result.frames()[2].difference_to_keyframe(), 0.5f, 1e-6f);
}

TEST(KeyframeExtractorTest, ThumbnailsSuppressPixelNoiseInTheDifference) {
  std::mt19937 generator(7);
  const Eigen::MatrixXf thumbnail_sized = Eigen::MatrixXf::Constant(120, 160, 0.5f);
  const Eigen::MatrixXf large = Eigen::MatrixXf::Constant(960, 1280, 0.5f);
  const KeyframeExtractionResult full_resolution = RunWithFirstFrameAsOnlyKeyframe(
      ToRgbImages({thumbnail_sized, MakeNoisyFrame(thumbnail_sized, generator)}));
  const KeyframeExtractionResult downsampled =
      RunWithFirstFrameAsOnlyKeyframe(ToRgbImages({large, MakeNoisyFrame(large, generator)}));
  ASSERT_EQ(full_resolution.frames().size(), 2u);
  ASSERT_EQ(downsampled.frames().size(), 2u);
  const float full_resolution_difference = full_resolution.frames()[1].difference_to_keyframe();
  EXPECT_NEAR(full_resolution_difference, 0.05f, 0.005f);
  EXPECT_LT(downsampled.frames()[1].difference_to_keyframe(), 0.3f * full_resolution_difference);
}

TEST(KeyframeExtractorTest, DifferenceIsSymmetricAndDeterministic) {
  const Eigen::MatrixXf first = BoxBlur(MakeCheckerboard(90, 250, 6), 1, 1);
  const Eigen::MatrixXf second = MakeCheckerboard(90, 250, 6, 3);
  const KeyframeExtractionResult forward =
      RunWithFirstFrameAsOnlyKeyframe(ToRgbImages({first, second}));
  const KeyframeExtractionResult backward =
      RunWithFirstFrameAsOnlyKeyframe(ToRgbImages({second, first}));
  const KeyframeExtractionResult repeated =
      RunWithFirstFrameAsOnlyKeyframe(ToRgbImages({first, second}));
  ASSERT_EQ(forward.frames().size(), 2u);
  ASSERT_EQ(backward.frames().size(), 2u);
  ASSERT_EQ(repeated.frames().size(), 2u);
  const float difference = forward.frames()[1].difference_to_keyframe();
  EXPECT_EQ(backward.frames()[1].difference_to_keyframe(), difference);
  EXPECT_EQ(repeated.frames()[1].difference_to_keyframe(), difference);
  EXPECT_GT(difference, 0.0f);
  EXPECT_LT(difference, 1.0f);
}

TEST(KeyframeExtractorTest, FrameOfAnotherSizeThanTheKeyframeStopsAsInvalidFrame) {
  const KeyframeExtractionResult result = RunWithFirstFrameAsOnlyKeyframe(
      ToRgbImages({MakeCheckerboard(4, 4, 2), MakeCheckerboard(4, 5, 2)}));
  EXPECT_EQ(result.failure(), KeyframeExtractionFailure::kInvalidFrame);
  EXPECT_EQ(result.failure_frame_index(), 1);
}

TEST(KeyframeExtractorTest, DifferenceToABlackKeyframeUsesBt601LumaWeights) {
  const KeyframeExtractionResult result = RunWithFirstFrameAsOnlyKeyframe(
      {MakeUniformRgbImage(0, 0, 0), MakeUniformRgbImage(255, 0, 0), MakeUniformRgbImage(0, 255, 0),
       MakeUniformRgbImage(0, 0, 255), MakeUniformRgbImage(10, 20, 30),
       MakeUniformRgbImage(255, 255, 255)});
  EXPECT_EQ(KeyframeIndices(result), (std::vector<int>{0}));
  ASSERT_EQ(result.frames().size(), 6u);
  EXPECT_NEAR(result.frames()[1].difference_to_keyframe(), 0.299f, 1e-6f);
  EXPECT_NEAR(result.frames()[2].difference_to_keyframe(), 0.587f, 1e-6f);
  EXPECT_NEAR(result.frames()[3].difference_to_keyframe(), 0.114f, 1e-6f);
  EXPECT_NEAR(result.frames()[4].difference_to_keyframe(),
              (0.299f * 10 + 0.587f * 20 + 0.114f * 30) / 255.0f, 1e-6f);
  EXPECT_NEAR(result.frames()[5].difference_to_keyframe(), 1.0f, 1e-6f);
}

TEST(KeyframeExtractorTest, InvalidImageStopsAsUndecodableFrame) {
  FixedVideoFrameStream empty_source = StreamOf({domain::frame::RgbImage{}});
  EXPECT_EQ(Extract(empty_source).failure(), KeyframeExtractionFailure::kUndecodableFrame);
  domain::frame::RgbImage short_buffer = MakeUniformRgbImage(1, 2, 3);
  short_buffer.pixels().resize(5);
  FixedVideoFrameStream short_source = StreamOf({short_buffer});
  EXPECT_EQ(Extract(short_source).failure(), KeyframeExtractionFailure::kUndecodableFrame);
}

}  // namespace phase::core::module

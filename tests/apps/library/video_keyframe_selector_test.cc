#include "phase/video_keyframe_selector.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <numeric>
#include <optional>
#include <stop_token>
#include <string>
#include <utility>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/module/input/keyframe_extractor.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/source_frame.h"
#include "test_support/fixed_video_frame_stream.h"
#include "tests/apps/library/point_cloud_reconstruction_test_support.h"

namespace phase {

static constexpr std::size_t kFrameCount = 90;
static constexpr std::size_t kFramesPerScene = 7;

static DecodedImage MakeSceneFrame(std::size_t index) {
  return test_support::MakeTexturedImage(160, 90,
                                         static_cast<std::uint32_t>(index / kFramesPerScene));
}

static std::vector<std::size_t> SelectWithTheKeyframeExtractor(
    const std::vector<std::size_t>& frame_indices) {
  std::vector<domain::frame::SourceFrame> frames;
  for (const std::size_t index : frame_indices) {
    DecodedImage decoded = MakeSceneFrame(index);
    std::shared_ptr<domain::frame::RgbImage> image = std::make_shared<domain::frame::RgbImage>();
    image->set_width(decoded.width());
    image->set_height(decoded.height());
    image->pixels() = std::move(decoded.pixels());
    domain::frame::SourceFrame frame;
    frame.set_index(static_cast<int>(index));
    frame.set_timestamp(static_cast<double>(index) / VideoKeyframeSelector::kFramesPerSecond_);
    frame.set_source_width(image->width());
    frame.set_source_height(image->height());
    frame.set_image(std::move(image));
    frames.push_back(std::move(frame));
  }
  test_support::FixedVideoFrameStream stream(std::move(frames));
  core::cache::ViewImageCache cache;
  const core::module::KeyframeExtractionResult extraction = core::module::KeyframeExtractor::Run(
      stream, cache, core::module::KeyframeExtractionOptions(), {});
  std::vector<std::size_t> keyframe_indices;
  for (const auto& keyframe : extraction.keyframes()) {
    keyframe_indices.push_back(static_cast<std::size_t>(keyframe.record().index()));
  }
  return keyframe_indices;
}

TEST(VideoKeyframeSelectorTest, SelectsTheFramesTheKeyframeExtractorSelects) {
  std::vector<std::size_t> every_index(kFrameCount);
  std::iota(every_index.begin(), every_index.end(), std::size_t{0});
  const test_support::FakeImageSequence frames(std::vector<std::string>(kFrameCount, "frame"),
                                               MakeSceneFrame);
  const std::optional<std::vector<std::size_t>> keyframes = VideoKeyframeSelector::Run(frames, {});

  ASSERT_TRUE(keyframes.has_value());
  EXPECT_EQ(*keyframes, SelectWithTheKeyframeExtractor(every_index));
  EXPECT_GT(keyframes->size(), 1u);
  EXPECT_LT(keyframes->size(), kFrameCount);
  EXPECT_EQ(frames.decode_count(), kFrameCount);
}

TEST(VideoKeyframeSelectorTest, DecodesEveryFrameOnceInOrder) {
  std::mutex mutex;
  std::vector<std::size_t> decoded_indices;
  const test_support::FakeImageSequence frames(std::vector<std::string>(20, "frame"),
                                               [&mutex, &decoded_indices](std::size_t index) {
                                                 const std::lock_guard<std::mutex> lock(mutex);
                                                 decoded_indices.push_back(index);
                                                 return MakeSceneFrame(index);
                                               });
  ASSERT_TRUE(VideoKeyframeSelector::Run(frames, {}).has_value());
  std::vector<std::size_t> every_index(20);
  std::iota(every_index.begin(), every_index.end(), std::size_t{0});
  EXPECT_EQ(decoded_indices, every_index);
}

TEST(VideoKeyframeSelectorTest, SkipsTheFramesThatCannotBeDecoded) {
  std::vector<std::size_t> decodable_indices;
  for (std::size_t index = 0; index < kFrameCount; ++index) {
    if (index % 3 != 1) {
      decodable_indices.push_back(index);
    }
  }
  const test_support::FakeImageSequence frames(
      std::vector<std::string>(kFrameCount, "frame"),
      [](std::size_t index) -> std::optional<DecodedImage> {
        if (index % 3 == 1) {
          return std::nullopt;
        }
        return MakeSceneFrame(index);
      });
  const std::optional<std::vector<std::size_t>> keyframes = VideoKeyframeSelector::Run(frames, {});

  ASSERT_TRUE(keyframes.has_value());
  EXPECT_EQ(*keyframes, SelectWithTheKeyframeExtractor(decodable_indices));
  EXPECT_FALSE(keyframes->empty());
}

TEST(VideoKeyframeSelectorTest, SelectsNothingFromNoFrames) {
  const test_support::FakeImageSequence frames({}, MakeSceneFrame);
  const std::optional<std::vector<std::size_t>> keyframes = VideoKeyframeSelector::Run(frames, {});
  ASSERT_TRUE(keyframes.has_value());
  EXPECT_TRUE(keyframes->empty());
}

TEST(VideoKeyframeSelectorTest, GivesNothingWhenStopped) {
  std::stop_source stop;
  stop.request_stop();
  const test_support::FakeImageSequence frames(std::vector<std::string>(20, "frame"),
                                               MakeSceneFrame);
  EXPECT_FALSE(VideoKeyframeSelector::Run(frames, stop.get_token()).has_value());
  EXPECT_EQ(frames.decode_count(), 0u);
}

}  // namespace phase

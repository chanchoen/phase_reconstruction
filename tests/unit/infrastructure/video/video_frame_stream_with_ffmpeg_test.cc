#include "infrastructure/video/video_frame_stream_with_ffmpeg.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/module/input/keyframe_extractor.h"
#include "video_test_support.h"

namespace phase::infrastructure::video {

using test_support::EncodeTestVideo;
using test_support::MakePatternFrame;
using test_support::ReadFrames;
using test_support::ScopedTempDirectory;
using test_support::UnicodeTempDirectoryLabel;

class VideoFrameStreamWithFfmpegTest : public ::testing::Test {
 protected:
  void SetUp() override {
    for (int frame = 0; frame < 30; ++frame) {
      source_frames_.push_back(MakePatternFrame(64, 48, 8, frame, false));
    }
    video_ = workspace_.path() / "clip 01 %d.mp4";
    EncodeTestVideo(source_frames_, 10, staging_.path(), video_);
  }

  static float CalculateLumaDifference(const domain::frame::RgbImage& first,
                                       const domain::frame::RgbImage& second) {
    double sum = 0.0;
    const std::size_t pixel_count =
        static_cast<std::size_t>(first.width()) * static_cast<std::size_t>(first.height());
    for (std::size_t pixel = 0; pixel < pixel_count; ++pixel) {
      sum += std::abs(static_cast<double>(CalculateLuma(first, pixel)) -
                      static_cast<double>(CalculateLuma(second, pixel)));
    }
    return static_cast<float>(std::clamp(sum / static_cast<double>(pixel_count), 0.0, 1.0));
  }

  ScopedTempDirectory workspace_{UnicodeTempDirectoryLabel()};
  ScopedTempDirectory staging_{"phase_video_staging"};
  std::vector<domain::frame::RgbImage> source_frames_;
  std::filesystem::path video_;

 private:
  static float CalculateLuma(const domain::frame::RgbImage& image, std::size_t pixel) {
    const std::size_t offset = pixel * domain::frame::RgbImage::kChannelCount_;
    const float luma = 0.299f * static_cast<float>(image.pixels()[offset]) +
                       0.587f * static_cast<float>(image.pixels()[offset + 1]) +
                       0.114f * static_cast<float>(image.pixels()[offset + 2]);
    return std::clamp(luma / 255.0f, 0.0f, 1.0f);
  }
};

TEST_F(VideoFrameStreamWithFfmpegTest, HandsOutEveryFrameInOrderWithoutFiles) {
  VideoFrameStreamWithFfmpeg stream(video_, core::ports::VideoDecodingOptions());
  const std::vector<domain::frame::SourceFrame> frames = ReadFrames(stream);
  const domain::frame::CaptureSet extracted = stream.Decoded();

  ASSERT_EQ(frames.size(), 30u);
  ASSERT_EQ(extracted.timestamps().size(), 30u);
  EXPECT_TRUE(extracted.image_names().empty());
  EXPECT_EQ(extracted.width(), 64);
  EXPECT_DOUBLE_EQ(extracted.frame_rate(), 10.0);
  for (std::size_t frame = 0; frame < 30; ++frame) {
    EXPECT_NEAR(extracted.timestamps()[frame], 0.1 * static_cast<double>(frame), 1e-6) << frame;
    EXPECT_EQ(frames[frame].index(), static_cast<int>(frame));
    EXPECT_DOUBLE_EQ(frames[frame].timestamp(), extracted.timestamps()[frame]);
  }
  for (std::size_t frame = 0; frame + 1 < 30; frame += 7) {
    const std::shared_ptr<const domain::frame::RgbImage>& decoded = frames[frame].image();
    ASSERT_NE(decoded, nullptr);
    ASSERT_EQ(decoded->width(), 64);
    ASSERT_EQ(decoded->height(), 48);
    const float own = CalculateLumaDifference(*decoded, source_frames_[frame]);
    const float neighbor = CalculateLumaDifference(*decoded, source_frames_[frame + 1]);
    EXPECT_LT(own, 0.03f) << frame;
    EXPECT_GT(neighbor, 3.0f * own) << frame;
  }
  EXPECT_EQ(std::distance(std::filesystem::directory_iterator(workspace_.path()),
                          std::filesystem::directory_iterator()),
            1)
      << "only the video";
}

TEST_F(VideoFrameStreamWithFfmpegTest, KnowsOnlyTheFramesHandedOutAndAStopHandsOutNoMore) {
  VideoFrameStreamWithFfmpeg stream(video_, core::ports::VideoDecodingOptions());
  for (int frame = 0; frame < 3; ++frame) {
    EXPECT_TRUE(stream.Next({}).has_value());
  }
  std::stop_source stop;
  stop.request_stop();
  EXPECT_FALSE(stream.Next(stop.get_token()).has_value());
  EXPECT_EQ(stream.Decoded().timestamps().size(), 3u);
  EXPECT_EQ(stream.Decoded().source_frame_indices(), (std::vector<std::int64_t>{0, 1, 2}));
}

TEST_F(VideoFrameStreamWithFfmpegTest, EndsForGoodAfterTheLastFrame) {
  VideoFrameStreamWithFfmpeg stream(video_, core::ports::VideoDecodingOptions());
  ReadFrames(stream);
  EXPECT_FALSE(stream.Next({}).has_value());
  EXPECT_EQ(stream.Decoded().timestamps().size(), 30u);
}

TEST_F(VideoFrameStreamWithFfmpegTest, EveryNthKeepsSourceTimestamps) {
  core::ports::VideoDecodingOptions options;
  options.set_every_nth(3);
  VideoFrameStreamWithFfmpeg stream(video_, options);
  const std::vector<domain::frame::SourceFrame> frames = ReadFrames(stream);
  const domain::frame::CaptureSet extracted = stream.Decoded();
  ASSERT_EQ(frames.size(), 10u);
  for (std::size_t frame = 0; frame < 10; ++frame) {
    EXPECT_NEAR(extracted.timestamps()[frame], 0.3 * static_cast<double>(frame), 1e-6) << frame;
  }
}

TEST_F(VideoFrameStreamWithFfmpegTest, FrameRateResamplesToConstantRate) {
  core::ports::VideoDecodingOptions options;
  options.set_frames_per_second(5.0);
  VideoFrameStreamWithFfmpeg stream(video_, options);
  const std::vector<domain::frame::SourceFrame> frames = ReadFrames(stream);
  const domain::frame::CaptureSet extracted = stream.Decoded();
  ASSERT_EQ(frames.size(), 15u);
  EXPECT_EQ(extracted.source_frame_indices()[1], 2);
  EXPECT_EQ(extracted.source_frame_indices()[14], 28);
  for (std::size_t frame = 0; frame < 15; ++frame) {
    EXPECT_NEAR(extracted.timestamps()[frame], 0.2 * static_cast<double>(frame), 1e-6) << frame;
  }
}

TEST_F(VideoFrameStreamWithFfmpegTest, ARateAboveTheVideosHandsOutEachSourceFrameOnce) {
  core::ports::VideoDecodingOptions options;
  options.set_frames_per_second(40.0);
  VideoFrameStreamWithFfmpeg stream(video_, options);
  ReadFrames(stream);
  const std::vector<std::int64_t> indices = stream.Decoded().source_frame_indices();
  ASSERT_EQ(indices.size(), 30u);
  for (std::size_t frame = 0; frame < indices.size(); ++frame) {
    EXPECT_EQ(indices[frame], static_cast<std::int64_t>(frame));
  }
}

TEST_F(VideoFrameStreamWithFfmpegTest, DownscalesTheLongSideButNeverUpscales) {
  core::ports::VideoDecodingOptions options;
  options.set_max_long_side(32);
  VideoFrameStreamWithFfmpeg small_stream(video_, options);
  const std::vector<domain::frame::SourceFrame> small = ReadFrames(small_stream);
  ASSERT_EQ(small.size(), 30u);
  EXPECT_EQ(small[29].image()->width(), 32);
  EXPECT_EQ(small[29].image()->height(), 24);
  EXPECT_EQ(small[29].source_width(), 64);
  EXPECT_EQ(small[29].source_height(), 48);
  options.set_max_long_side(1000);
  VideoFrameStreamWithFfmpeg full_stream(video_, options);
  const std::vector<domain::frame::SourceFrame> full = ReadFrames(full_stream);
  EXPECT_EQ(full[0].image()->width(), 64);
  EXPECT_EQ(full[0].image()->height(), 48);
}

TEST_F(VideoFrameStreamWithFfmpegTest, HandlesHostilePathCharacters) {
  const std::filesystem::path odd_video = workspace_.path() / "-i x;$(touch pwned) 'q' %03d.mp4";
  std::filesystem::copy_file(video_, odd_video);
  core::ports::VideoDecodingOptions options;
  options.set_every_nth(10);
  VideoFrameStreamWithFfmpeg stream(odd_video, options);
  EXPECT_EQ(ReadFrames(stream).size(), 3u);
  EXPECT_FALSE(std::filesystem::exists(workspace_.path() / "pwned"));
  EXPECT_FALSE(std::filesystem::exists(std::filesystem::current_path() / "pwned"));
}

TEST_F(VideoFrameStreamWithFfmpegTest, RejectsInvalidRequests) {
  core::ports::VideoDecodingOptions both;
  both.set_frames_per_second(2.0);
  both.set_every_nth(2);
  EXPECT_THROW(VideoFrameStreamWithFfmpeg(video_, both), std::invalid_argument);
  core::ports::VideoDecodingOptions negative;
  negative.set_max_long_side(-1);
  EXPECT_THROW(VideoFrameStreamWithFfmpeg(video_, negative), std::invalid_argument);
  EXPECT_THROW(VideoFrameStreamWithFfmpeg(workspace_.path() / "absent.mp4",
                                          core::ports::VideoDecodingOptions()),
               std::invalid_argument);
}

TEST_F(VideoFrameStreamWithFfmpegTest, CorruptVideoCarriesToolDiagnostics) {
  const std::filesystem::path broken = workspace_.path() / "broken.mp4";
  std::ofstream(broken) << std::string(2048, '\x01');
  try {
    VideoFrameStreamWithFfmpeg stream(broken, core::ports::VideoDecodingOptions());
    FAIL() << "expected std::runtime_error";
  } catch (const std::runtime_error& error) {
    EXPECT_NE(std::string(error.what()).find("Invalid data"), std::string::npos) << error.what();
  }
}

TEST_F(VideoFrameStreamWithFfmpegTest, VideoToStoredKeyframesEndToEnd) {
  std::vector<domain::frame::RgbImage> shots;
  for (int frame = 0; frame < 30; ++frame) {
    const int shot = frame / 10;
    shots.push_back(MakePatternFrame(96, 64, shot == 2 ? 4 : 8, 0, shot == 1));
  }
  const std::filesystem::path shots_video = workspace_.path() / "three shots.mp4";
  ScopedTempDirectory staging("phase_video_staging");
  EncodeTestVideo(shots, 10, staging.path(), shots_video);

  core::cache::ViewImageCache store;
  VideoFrameStreamWithFfmpeg stream(shots_video, core::ports::VideoDecodingOptions());
  const core::module::KeyframeExtractionResult result = core::module::KeyframeExtractor::Run(
      stream, store, core::module::KeyframeExtractionOptions(), {});

  const std::vector<domain::frame::FrameRecord>& frames = result.frames();
  const std::vector<domain::frame::Keyframe>& keyframes = result.keyframes();
  ASSERT_EQ(frames.size(), 30u);
  ASSERT_EQ(keyframes.size(), 3u);
  EXPECT_EQ(store.entry_count(), 3u);
  for (std::size_t shot = 0; shot < 3; ++shot) {
    const domain::frame::Keyframe& keyframe = keyframes[shot];
    const int first_frame = static_cast<int>(shot) * 10;
    EXPECT_GE(keyframe.record().index(), first_frame);
    EXPECT_LE(keyframe.record().index(), first_frame + 4);
    EXPECT_NEAR(keyframe.record().timestamp(), 0.1 * keyframe.record().index(), 1e-6);
    EXPECT_NE(store.Read(keyframe.image_source()), nullptr);
  }
  for (const auto& record : frames) {
    if (record.index() % 10 >= 5) {
      EXPECT_LT(record.difference_to_keyframe(), 0.08f) << record.index();
    }
  }
}

}  // namespace phase::infrastructure::video

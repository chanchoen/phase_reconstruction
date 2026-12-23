#include "infrastructure/video/video_frame_decoder_with_ffmpeg.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <vector>

#include "video_test_support.h"

namespace phase::infrastructure::video {

using test_support::EncodeTestVideo;
using test_support::MakePatternFrame;
using test_support::ScopedTempDirectory;
using test_support::UnicodeTempDirectoryLabel;

TEST(VideoFrameDecoderWithFfmpeg, GivesEachDeliveredFrameItsSourceFrameIndex) {
  const ScopedTempDirectory workspace(UnicodeTempDirectoryLabel());
  const ScopedTempDirectory staging("phase decoder staging");
  std::vector<domain::frame::RgbImage> frames;
  for (int frame = 0; frame < 20; ++frame) {
    frames.push_back(MakePatternFrame(64, 48, 8, frame, false));
  }
  const std::filesystem::path video = workspace.path() / "clip.mp4";
  EncodeTestVideo(frames, 10, staging.path() / "frames", video);

  VideoFrameDecoderWithFfmpeg decoder;
  EXPECT_EQ(decoder.ToolVersion().rfind("ffmpeg ", 0), 0u) << decoder.ToolVersion();
  core::ports::VideoDecodingOptions options;
  options.set_every_nth(4);
  const std::unique_ptr<core::ports::VideoFrameStream> stream = decoder.Open(video, options);
  EXPECT_EQ(test_support::ReadFrames(*stream).size(), 5u);
  const domain::frame::CaptureSet decoded = stream->Decoded();
  EXPECT_EQ(decoded.source_frame_indices(), (std::vector<std::int64_t>{0, 4, 8, 12, 16}));
  EXPECT_EQ(decoded.width(), 64);
  EXPECT_EQ(decoded.height(), 48);
  EXPECT_NEAR(decoded.frame_rate(), 10.0, 1e-6);

  options.set_every_nth(1);
  options.set_frames_per_second(5.0);
  const std::unique_ptr<core::ports::VideoFrameStream> resampled = decoder.Open(video, options);
  ASSERT_GE(test_support::ReadFrames(*resampled).size(), 9u);
  EXPECT_EQ(resampled->Decoded().source_frame_indices()[1], 2);
}

}  // namespace phase::infrastructure::video

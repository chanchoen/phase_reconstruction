#include "infrastructure/video/video_stream_reader_with_ffmpeg.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "video_test_support.h"

namespace phase::infrastructure::video {

using test_support::EncodeTestVideo;
using test_support::MakePatternFrame;
using test_support::ScopedTempDirectory;
using test_support::UnicodeTempDirectoryLabel;

class VideoStreamReaderWithFfmpegTest : public ::testing::Test {
 protected:
  void SetUp() override {
    std::vector<domain::frame::RgbImage> frames;
    for (int frame = 0; frame < kFrameCount_; ++frame) {
      frames.push_back(MakePatternFrame(64, 48, 8, frame, false));
    }
    video_ = workspace_.path() / "clip 100%.avi";
    EncodeTestVideo(frames, kFrameRate_, staging_.path(), video_);
  }

  static void FreeFrame(AVFrame* frame) { av_frame_free(&frame); }

  static constexpr int kFrameCount_ = 12;
  static constexpr int kFrameRate_ = 10;

  ScopedTempDirectory workspace_{UnicodeTempDirectoryLabel()};
  ScopedTempDirectory staging_{"phase_reader_staging"};
  std::filesystem::path video_;
};

TEST_F(VideoStreamReaderWithFfmpegTest, ReadsTheMetadataOfTheVideoStream) {
  const VideoStreamReaderWithFfmpeg reader(video_);
  const VideoMetadata& metadata = reader.Metadata();
  EXPECT_EQ(metadata.codec_name(), "mjpeg");
  EXPECT_EQ(metadata.width(), 64);
  EXPECT_EQ(metadata.height(), 48);
  EXPECT_DOUBLE_EQ(metadata.frame_rate(), 10.0);
  EXPECT_EQ(metadata.frame_count(), kFrameCount_);
  EXPECT_NEAR(metadata.duration(), 1.2, 1e-6);
  EXPECT_EQ(reader.ClockwiseQuarterTurns(), 0);
}

TEST_F(VideoStreamReaderWithFfmpegTest, DecodesEveryFrameWithItsTimestamp) {
  VideoStreamReaderWithFfmpeg reader(video_);
  reader.OpenDecoder();
  std::unique_ptr<AVFrame, void (*)(AVFrame*)> frame(av_frame_alloc(), &FreeFrame);
  std::vector<std::int64_t> timestamps;
  while (reader.ReadFrame(frame.get())) {
    EXPECT_EQ(frame->width, 64);
    EXPECT_EQ(reader.CalculateFrameDuration(*frame), 1);
    timestamps.push_back(reader.CalculateRelativeTimestamp(*frame));
  }
  ASSERT_EQ(timestamps.size(), static_cast<std::size_t>(kFrameCount_));
  for (std::size_t position = 0; position < timestamps.size(); ++position) {
    EXPECT_EQ(timestamps[position], static_cast<std::int64_t>(position));
  }
  EXPECT_EQ(reader.TimeBase().num, 1);
  EXPECT_EQ(reader.TimeBase().den, kFrameRate_);
}

TEST_F(VideoStreamReaderWithFfmpegTest, AFileWithoutVideoNamesTheProblem) {
  const std::filesystem::path broken = workspace_.path() / "broken.mp4";
  std::ofstream(broken) << std::string(2048, '\x01');
  try {
    const VideoStreamReaderWithFfmpeg reader(broken);
    FAIL() << "expected std::runtime_error";
  } catch (const std::runtime_error& error) {
    EXPECT_NE(std::string(error.what()).find("Invalid data"), std::string::npos) << error.what();
  }
}

}  // namespace phase::infrastructure::video

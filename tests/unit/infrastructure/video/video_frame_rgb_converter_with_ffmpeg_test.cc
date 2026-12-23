#include "infrastructure/video/video_frame_rgb_converter_with_ffmpeg.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <memory>

namespace phase::infrastructure::video {

class VideoFrameRgbConverterWithFfmpegTest : public ::testing::Test {
 protected:
  static void FreeFrame(AVFrame* frame) { av_frame_free(&frame); }

  static std::unique_ptr<AVFrame, void (*)(AVFrame*)> MakeGrayFrame(AVPixelFormat format,
                                                                    std::uint8_t luma) {
    std::unique_ptr<AVFrame, void (*)(AVFrame*)> frame(av_frame_alloc(), &FreeFrame);
    frame->format = format;
    frame->width = kWidth_;
    frame->height = kHeight_;
    EXPECT_EQ(av_frame_get_buffer(frame.get(), 0), 0);
    for (int row = 0; row < kHeight_; ++row) {
      std::memset(frame->data[0] + row * frame->linesize[0], luma, kWidth_);
    }
    for (int plane = 1; plane < 3; ++plane) {
      for (int row = 0; row < kHeight_ / 2; ++row) {
        std::memset(frame->data[plane] + row * frame->linesize[plane], kNeutralChroma_,
                    kWidth_ / 2);
      }
    }
    return frame;
  }

  static constexpr int kWidth_ = 16;
  static constexpr int kHeight_ = 8;
  static constexpr std::uint8_t kNeutralChroma_ = 128;
};

TEST_F(VideoFrameRgbConverterWithFfmpegTest, ConvertsLimitedRangeVideoToFullRangeRgb) {
  VideoFrameRgbConverterWithFfmpeg converter;
  const domain::frame::RgbImage white =
      converter.Convert(*MakeGrayFrame(AV_PIX_FMT_YUV420P, 235), kWidth_, kHeight_);
  ASSERT_TRUE(white.IsValid());
  EXPECT_GE(white.pixels()[0], 250);
  const domain::frame::RgbImage black =
      converter.Convert(*MakeGrayFrame(AV_PIX_FMT_YUV420P, 16), kWidth_, kHeight_);
  EXPECT_LE(black.pixels()[0], 5);
}

TEST_F(VideoFrameRgbConverterWithFfmpegTest, ScalesToTheRequestedSize) {
  VideoFrameRgbConverterWithFfmpeg converter;
  const domain::frame::RgbImage half =
      converter.Convert(*MakeGrayFrame(AV_PIX_FMT_YUVJ420P, 128), kWidth_ / 2, kHeight_ / 2);
  EXPECT_EQ(half.width(), kWidth_ / 2);
  EXPECT_EQ(half.height(), kHeight_ / 2);
  EXPECT_NEAR(half.pixels()[0], 128, 2);
}

}  // namespace phase::infrastructure::video

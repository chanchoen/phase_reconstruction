#include "infrastructure/video/video_frame_rgb_converter_with_ffmpeg.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>

#include "domain/frame/stored_image_size_policy.h"

namespace phase::infrastructure::video {

class VideoFrameRgbConverterWithFfmpegTest : public ::testing::Test {
 protected:
  static void FreeFrame(AVFrame* frame) { av_frame_free(&frame); }

  static std::unique_ptr<AVFrame, void (*)(AVFrame*)> MakeGrayFrame(AVPixelFormat format,
                                                                    std::uint8_t luma) {
    return MakeGrayFrame(format, luma, kWidth_);
  }

  static std::unique_ptr<AVFrame, void (*)(AVFrame*)> MakeGrayFrame(AVPixelFormat format,
                                                                    std::uint8_t luma, int width) {
    std::unique_ptr<AVFrame, void (*)(AVFrame*)> frame(av_frame_alloc(), &FreeFrame);
    frame->format = format;
    frame->width = width;
    frame->height = kHeight_;
    EXPECT_EQ(av_frame_get_buffer(frame.get(), 0), 0);
    for (int row = 0; row < kHeight_; ++row) {
      std::memset(frame->data[0] + row * frame->linesize[0], luma, width);
    }
    for (int plane = 1; plane < 3; ++plane) {
      for (int row = 0; row < kHeight_ / 2; ++row) {
        std::memset(frame->data[plane] + row * frame->linesize[plane], kNeutralChroma_,
                    (width + 1) / 2);
      }
    }
    return frame;
  }

  static std::uint8_t ColumnLuma(int row, int column) {
    return static_cast<std::uint8_t>(kLumaPerColumn_ * column + kLumaPerRow_ * row);
  }

  static int CountWrongPixels(const domain::frame::RgbImage& image) {
    int wrong_pixel_count = 0;
    for (int row = 0; row < image.height(); ++row) {
      for (int column = 0; column < image.width(); ++column) {
        const std::size_t pixel =
            static_cast<std::size_t>(row) * image.width() + static_cast<std::size_t>(column);
        const int red = image.pixels()[pixel * domain::frame::RgbImage::kChannelCount_];
        wrong_pixel_count += std::abs(red - ColumnLuma(row, column)) > kTolerance_ ? 1 : 0;
      }
    }
    return wrong_pixel_count;
  }

  static void ExpectEveryColumnOfEveryWidth() {
    VideoFrameRgbConverterWithFfmpeg converter;
    for (int width = kWidth_; width <= kMaxLongSide_; ++width) {
      const std::unique_ptr<AVFrame, void (*)(AVFrame*)> frame =
          MakeGrayFrame(AV_PIX_FMT_YUVJ420P, 0, width);
      for (int row = 0; row < kHeight_; ++row) {
        for (int column = 0; column < width; ++column) {
          frame->data[0][row * frame->linesize[0] + column] = ColumnLuma(row, column);
        }
      }
      const domain::frame::RgbImage image = converter.Convert(*frame, width, kHeight_);
      ASSERT_TRUE(image.IsValid());
      ASSERT_EQ(image.width(), width);
      EXPECT_EQ(CountWrongPixels(image), 0) << "width " << width;
    }
  }

  static constexpr int kWidth_ = 16;
  static constexpr int kHeight_ = 8;
  static constexpr std::uint8_t kNeutralChroma_ = 128;
  static constexpr int kMaxLongSide_ = domain::frame::StoredImageSizePolicy::kMaxLongSide_;
  static constexpr int kLumaPerColumn_ = 7;
  static constexpr int kLumaPerRow_ = 3;
  static constexpr int kTolerance_ = 2;
  static constexpr std::uint8_t kReddishBlueChroma_ = 90;
  static constexpr std::uint8_t kReddishRedChroma_ = 200;
  static constexpr int kNoCpuFlags_ = 0;
  static constexpr int kDetectedCpuFlags_ = -1;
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

TEST_F(VideoFrameRgbConverterWithFfmpegTest, KeepsEveryColumnOfAnUnscaledFrameOfAnyWidth) {
  ExpectEveryColumnOfEveryWidth();
}

TEST_F(VideoFrameRgbConverterWithFfmpegTest, KeepsEveryColumnWithoutVectorInstructions) {
  av_force_cpu_flags(kNoCpuFlags_);
  ExpectEveryColumnOfEveryWidth();
  av_force_cpu_flags(kDetectedCpuFlags_);
}

TEST_F(VideoFrameRgbConverterWithFfmpegTest, GivesTheLastColumnOfAnOddWidthItsColour) {
  const int width = kWidth_ + 1;
  const std::unique_ptr<AVFrame, void (*)(AVFrame*)> frame =
      MakeGrayFrame(AV_PIX_FMT_YUV420P, 128, width);
  for (int row = 0; row < kHeight_ / 2; ++row) {
    std::memset(frame->data[1] + row * frame->linesize[1], kReddishBlueChroma_, (width + 1) / 2);
    std::memset(frame->data[2] + row * frame->linesize[2], kReddishRedChroma_, (width + 1) / 2);
  }
  for (const int cpu_flags : {kNoCpuFlags_, kDetectedCpuFlags_}) {
    av_force_cpu_flags(cpu_flags);
    VideoFrameRgbConverterWithFfmpeg converter;
    const domain::frame::RgbImage image = converter.Convert(*frame, width, kHeight_);
    ASSERT_TRUE(image.IsValid());
    const std::uint8_t* first = image.pixels().data();
    const std::uint8_t* last = first + (width - 1) * domain::frame::RgbImage::kChannelCount_;
    EXPECT_GT(first[0], first[2]);
    for (int channel = 0; channel < domain::frame::RgbImage::kChannelCount_; ++channel) {
      EXPECT_NEAR(last[channel], first[channel], kTolerance_) << "channel " << channel;
    }
  }
}

}  // namespace phase::infrastructure::video

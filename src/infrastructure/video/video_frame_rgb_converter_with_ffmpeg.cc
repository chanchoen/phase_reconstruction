#include "infrastructure/video/video_frame_rgb_converter_with_ffmpeg.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace phase::infrastructure::video {

VideoFrameRgbConverterWithFfmpeg::~VideoFrameRgbConverterWithFfmpeg() {
  av_frame_free(&padded_);
  sws_freeContext(context_);
}

domain::frame::RgbImage VideoFrameRgbConverterWithFfmpeg::Convert(const AVFrame& frame, int width,
                                                                  int height) {
  PrepareContext(frame, width, height);
  PreparePaddedFrame(width, height);
  const int rows = sws_scale(context_, frame.data, frame.linesize, 0, frame.height, padded_->data,
                             padded_->linesize);
  if (rows != height) {
    throw std::runtime_error("Could not convert a decoded video frame to RGB.");
  }
  return CopyImage(*padded_);
}

void VideoFrameRgbConverterWithFfmpeg::PrepareContext(const AVFrame& frame, int width, int height) {
  context_ = sws_getCachedContext(
      context_, frame.width, frame.height, static_cast<AVPixelFormat>(frame.format), width, height,
      AV_PIX_FMT_RGB24, CalculateScalingFlags(frame, width, height), nullptr, nullptr, nullptr);
  if (context_ == nullptr) {
    throw std::runtime_error("Could not prepare the RGB conversion of a decoded video frame.");
  }
  sws_setColorspaceDetails(context_, sws_getCoefficients(frame.colorspace),
                           IsFullRange(frame) ? 1 : 0, sws_getCoefficients(SWS_CS_DEFAULT), 1, 0,
                           kUnitScale_, kUnitScale_);
}

int VideoFrameRgbConverterWithFfmpeg::CalculateScalingFlags(const AVFrame& frame, int width,
                                                            int height) {
  const bool is_unscaled = frame.width == width && frame.height == height;
  const bool has_unpaired_column = width % kPairedColumnCount_ != 0;
  return is_unscaled && has_unpaired_column ? SWS_AREA | kNoPairedColumnConversion_ : SWS_AREA;
}

bool VideoFrameRgbConverterWithFfmpeg::IsFullRange(const AVFrame& frame) {
  switch (static_cast<AVPixelFormat>(frame.format)) {
    case AV_PIX_FMT_YUVJ420P:
    case AV_PIX_FMT_YUVJ422P:
    case AV_PIX_FMT_YUVJ444P:
    case AV_PIX_FMT_YUVJ440P:
    case AV_PIX_FMT_YUVJ411P:
      return true;
    default:
      return frame.color_range == AVCOL_RANGE_JPEG;
  }
}

void VideoFrameRgbConverterWithFfmpeg::PreparePaddedFrame(int width, int height) {
  if (padded_ != nullptr && padded_->width == width && padded_->height == height) {
    return;
  }
  av_frame_free(&padded_);
  padded_ = av_frame_alloc();
  if (padded_ != nullptr) {
    padded_->format = AV_PIX_FMT_RGB24;
    padded_->width = width;
    padded_->height = height;
  }
  if (padded_ == nullptr || av_frame_get_buffer(padded_, kDefaultAlignment_) < 0) {
    av_frame_free(&padded_);
    throw std::runtime_error("Out of memory while converting a decoded video frame to RGB.");
  }
}

domain::frame::RgbImage VideoFrameRgbConverterWithFfmpeg::CopyImage(const AVFrame& padded) {
  domain::frame::RgbImage image;
  image.set_width(padded.width);
  image.set_height(padded.height);
  const std::size_t row_bytes =
      static_cast<std::size_t>(padded.width) * domain::frame::RgbImage::kChannelCount_;
  std::vector<std::uint8_t>& pixels = image.pixels();
  pixels.resize(row_bytes * static_cast<std::size_t>(padded.height));
  for (int row = 0; row < padded.height; ++row) {
    const std::uint8_t* source =
        padded.data[0] + static_cast<std::ptrdiff_t>(row) * padded.linesize[0];
    std::copy_n(source, row_bytes, pixels.data() + static_cast<std::size_t>(row) * row_bytes);
  }
  return image;
}

}  // namespace phase::infrastructure::video

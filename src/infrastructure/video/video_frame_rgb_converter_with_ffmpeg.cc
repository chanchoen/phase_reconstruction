#include "infrastructure/video/video_frame_rgb_converter_with_ffmpeg.h"

#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace phase::infrastructure::video {

VideoFrameRgbConverterWithFfmpeg::~VideoFrameRgbConverterWithFfmpeg() {
  sws_freeContext(context_);
}

domain::frame::RgbImage VideoFrameRgbConverterWithFfmpeg::Convert(const AVFrame& frame, int width,
                                                                  int height) {
  PrepareContext(frame, width, height);
  const std::size_t channels = domain::frame::RgbImage::kChannelCount_;
  domain::frame::RgbImage image;
  image.set_width(width);
  image.set_height(height);
  std::vector<std::uint8_t>& pixels = image.pixels();
  pixels.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * channels);
  std::uint8_t* planes[AV_NUM_DATA_POINTERS] = {pixels.data()};
  int strides[AV_NUM_DATA_POINTERS] = {width * static_cast<int>(channels)};
  const int rows =
      sws_scale(context_, frame.data, frame.linesize, 0, frame.height, planes, strides);
  if (rows != height) {
    throw std::runtime_error("Could not convert a decoded video frame to RGB.");
  }
  return image;
}

void VideoFrameRgbConverterWithFfmpeg::PrepareContext(const AVFrame& frame, int width, int height) {
  context_ = sws_getCachedContext(context_, frame.width, frame.height,
                                  static_cast<AVPixelFormat>(frame.format), width, height,
                                  AV_PIX_FMT_RGB24, SWS_AREA, nullptr, nullptr, nullptr);
  if (context_ == nullptr) {
    throw std::runtime_error("Could not prepare the RGB conversion of a decoded video frame.");
  }
  sws_setColorspaceDetails(context_, sws_getCoefficients(frame.colorspace),
                           IsFullRange(frame) ? 1 : 0, sws_getCoefficients(SWS_CS_DEFAULT), 1, 0,
                           kUnitScale_, kUnitScale_);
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

}  // namespace phase::infrastructure::video

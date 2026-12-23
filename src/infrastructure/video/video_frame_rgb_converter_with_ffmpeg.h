#ifndef INFRASTRUCTURE_VIDEO_VIDEO_FRAME_RGB_CONVERTER_WITH_FFMPEG_H_
#define INFRASTRUCTURE_VIDEO_VIDEO_FRAME_RGB_CONVERTER_WITH_FFMPEG_H_

#include "wrapped_external/ffmpeg_include.h"

#include "domain/frame/rgb_image.h"

namespace phase::infrastructure::video {

class VideoFrameRgbConverterWithFfmpeg {
 public:
  VideoFrameRgbConverterWithFfmpeg() = default;
  ~VideoFrameRgbConverterWithFfmpeg();
  VideoFrameRgbConverterWithFfmpeg(const VideoFrameRgbConverterWithFfmpeg&) = delete;
  VideoFrameRgbConverterWithFfmpeg& operator=(const VideoFrameRgbConverterWithFfmpeg&) = delete;

  domain::frame::RgbImage Convert(const AVFrame& frame, int width, int height);

 private:
  void PrepareContext(const AVFrame& frame, int width, int height);
  static bool IsFullRange(const AVFrame& frame);

  SwsContext* context_ = nullptr;

  static constexpr int kUnitScale_ = 1 << 16;
};

}  // namespace phase::infrastructure::video

#endif  // INFRASTRUCTURE_VIDEO_VIDEO_FRAME_RGB_CONVERTER_WITH_FFMPEG_H_

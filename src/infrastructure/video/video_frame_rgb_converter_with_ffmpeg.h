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
  static int CalculateScalingFlags(const AVFrame& frame, int width, int height);
  static bool IsFullRange(const AVFrame& frame);
  void PreparePaddedFrame(int width, int height);
  static domain::frame::RgbImage CopyImage(const AVFrame& padded);

  SwsContext* context_ = nullptr;
  AVFrame* padded_ = nullptr;

  static constexpr int kUnitScale_ = 1 << 16;
  static constexpr int kDefaultAlignment_ = 0;
  static constexpr int kPairedColumnCount_ = 2;
  static constexpr int kNoPairedColumnConversion_ = SWS_ACCURATE_RND;
};

}  // namespace phase::infrastructure::video

#endif  // INFRASTRUCTURE_VIDEO_VIDEO_FRAME_RGB_CONVERTER_WITH_FFMPEG_H_

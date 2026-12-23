#ifndef INFRASTRUCTURE_VIDEO_VIDEO_FRAME_STREAM_WITH_FFMPEG_H_
#define INFRASTRUCTURE_VIDEO_VIDEO_FRAME_STREAM_WITH_FFMPEG_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <stop_token>

#include "wrapped_external/ffmpeg_include.h"

#include "core/ports/input/video_frame_decoder.h"
#include "core/ports/input/video_frame_stream.h"
#include "domain/frame/capture_set.h"
#include "domain/frame/source_frame.h"
#include "infrastructure/video/video_frame_rgb_converter_with_ffmpeg.h"
#include "infrastructure/video/video_stream_reader_with_ffmpeg.h"

namespace phase::infrastructure::video {

class VideoFrameStreamWithFfmpeg final : public core::ports::VideoFrameStream {
 public:
  VideoFrameStreamWithFfmpeg(const std::filesystem::path& video_path,
                             const core::ports::VideoDecodingOptions& options);
  VideoFrameStreamWithFfmpeg(const VideoFrameStreamWithFfmpeg&) = delete;
  VideoFrameStreamWithFfmpeg& operator=(const VideoFrameStreamWithFfmpeg&) = delete;

  std::optional<domain::frame::SourceFrame> Next(std::stop_token stop_token) override;
  domain::frame::CaptureSet Decoded() const override;

 private:
  using FramePointer = std::unique_ptr<AVFrame, void (*)(AVFrame*)>;

  struct RateSelection {
    AVRational slot_duration = {0, 1};
    std::int64_t next_slot = 0;
    bool has_slot = false;
    bool has_pending = false;
    std::int64_t pending_end = 0;
  };

  static core::ports::VideoDecodingOptions RequireOptions(
      const core::ports::VideoDecodingOptions& options);
  static std::filesystem::path RequireVideoFile(const std::filesystem::path& video_path);
  static domain::frame::CaptureSet StartDecoded(const VideoMetadata& metadata);
  std::optional<domain::frame::SourceFrame> Finish();
  std::optional<domain::frame::SourceFrame> SelectEveryNth();
  std::optional<domain::frame::SourceFrame> SelectAtRate();
  std::optional<domain::frame::SourceFrame> FinishAtRate();
  static std::int64_t CalculateSlot(std::int64_t timestamp, AVRational time_base,
                                    AVRational slot_duration);
  domain::frame::SourceFrame HandOut(const AVFrame& frame, double timestamp);
  static double CalculateSeconds(std::int64_t timestamp, AVRational time_base);
  double CalculateTimestamp(double reported, std::size_t position) const;
  std::int64_t CalculateSourceIndex(double timestamp, std::size_t position) const;
  static void FreeFrame(AVFrame* frame);
  static FramePointer AllocateFrame();

  static constexpr int kMaxRateDenominator_ = 1001000;

  core::ports::VideoDecodingOptions options_;
  std::filesystem::path video_path_;
  VideoStreamReaderWithFfmpeg reader_;
  VideoFrameRgbConverterWithFfmpeg converter_;
  int clockwise_quarter_turns_ = 0;
  domain::frame::CaptureSet decoded_;
  FramePointer frame_;
  FramePointer pending_;
  RateSelection selection_;
  std::int64_t read_count_ = 0;
  bool is_finished_ = false;
};

}  // namespace phase::infrastructure::video

#endif  // INFRASTRUCTURE_VIDEO_VIDEO_FRAME_STREAM_WITH_FFMPEG_H_

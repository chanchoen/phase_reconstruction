#ifndef INFRASTRUCTURE_VIDEO_VIDEO_STREAM_READER_WITH_FFMPEG_H_
#define INFRASTRUCTURE_VIDEO_VIDEO_STREAM_READER_WITH_FFMPEG_H_

#include <cstdint>
#include <filesystem>
#include <string>

#include "wrapped_external/ffmpeg_include.h"

namespace phase::infrastructure::video {

class VideoMetadata {
 public:
  const std::string& codec_name() const;
  void set_codec_name(const std::string& codec_name);
  int width() const;
  void set_width(int width);
  int height() const;
  void set_height(int height);
  double frame_rate() const;
  void set_frame_rate(double frame_rate);
  double duration() const;
  void set_duration(double duration);
  double start_time() const;
  void set_start_time(double start_time);
  std::int64_t frame_count() const;
  void set_frame_count(std::int64_t frame_count);

 private:
  std::string codec_name_;
  int width_ = 0;
  int height_ = 0;
  double frame_rate_ = 0.0;
  double duration_ = 0.0;
  double start_time_ = 0.0;
  std::int64_t frame_count_ = 0;
};

class VideoStreamReaderWithFfmpeg {
 public:
  explicit VideoStreamReaderWithFfmpeg(const std::filesystem::path& video_path);
  ~VideoStreamReaderWithFfmpeg();
  VideoStreamReaderWithFfmpeg(const VideoStreamReaderWithFfmpeg&) = delete;
  VideoStreamReaderWithFfmpeg& operator=(const VideoStreamReaderWithFfmpeg&) = delete;

  const VideoMetadata& Metadata() const;
  int ClockwiseQuarterTurns() const;
  AVRational TimeBase() const;
  void OpenDecoder();
  bool ReadFrame(AVFrame* frame);
  std::int64_t CalculateRelativeTimestamp(const AVFrame& frame) const;
  std::int64_t CalculateFrameDuration(const AVFrame& frame) const;

  static std::string ErrorText(int code);

  static constexpr std::int64_t kNoTimestamp_ = AV_NOPTS_VALUE;

 private:
  void OpenInput();
  void FindVideoStream();
  void SendNextPacket();
  void Close();
  VideoMetadata ReadMetadata() const;
  int ReadClockwiseQuarterTurns() const;
  std::string DescribeFailure(const std::string& what, int code) const;
  static double CalculateRate(AVRational average, AVRational real);
  static bool IsFrameSide(int side);

  std::filesystem::path video_path_;
  AVFormatContext* format_ = nullptr;
  AVCodecContext* codec_ = nullptr;
  AVPacket* packet_ = nullptr;
  AVStream* stream_ = nullptr;
  std::int64_t start_offset_ = 0;
  bool is_input_done_ = false;
  VideoMetadata metadata_;
  int clockwise_quarter_turns_ = 0;

  static constexpr const char* kSupportedCodecs_ =
      "H.264, HEVC, VP8, VP9, MPEG-4 Part 2, MPEG-2, Motion JPEG, ProRes";
  static constexpr int kQuarterTurnDegrees_ = 90;
  static constexpr int kQuarterTurnsPerRevolution_ = 4;
  static constexpr int kDisplayMatrixBytes_ = 9 * 4;
};

}  // namespace phase::infrastructure::video

#endif  // INFRASTRUCTURE_VIDEO_VIDEO_STREAM_READER_WITH_FFMPEG_H_

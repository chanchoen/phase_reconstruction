#include "infrastructure/video/video_stream_reader_with_ffmpeg.h"

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <stdexcept>

#include "core/io/path/path_text_converter.h"

namespace phase::infrastructure::video {

VideoStreamReaderWithFfmpeg::VideoStreamReaderWithFfmpeg(const std::filesystem::path& video_path)
    : video_path_(video_path) {
  try {
    OpenInput();
    FindVideoStream();
    metadata_ = ReadMetadata();
    clockwise_quarter_turns_ = ReadClockwiseQuarterTurns();
  } catch (...) {
    Close();
    throw;
  }
}

VideoStreamReaderWithFfmpeg::~VideoStreamReaderWithFfmpeg() {
  Close();
}

AVRational VideoStreamReaderWithFfmpeg::TimeBase() const {
  return stream_->time_base;
}

void VideoStreamReaderWithFfmpeg::OpenDecoder() {
  const AVCodec* decoder = avcodec_find_decoder(stream_->codecpar->codec_id);
  if (decoder == nullptr) {
    throw std::runtime_error(
        core::io::PathTextConverter::Run(video_path_) + ": the " + metadata_.codec_name() +
        " video codec is not supported (supported: " + kSupportedCodecs_ + ").");
  }
  codec_ = avcodec_alloc_context3(decoder);
  packet_ = av_packet_alloc();
  if (codec_ == nullptr || packet_ == nullptr) {
    throw std::runtime_error("Out of memory while preparing the video decoder.");
  }
  const int copied = avcodec_parameters_to_context(codec_, stream_->codecpar);
  if (copied < 0) {
    throw std::runtime_error(DescribeFailure("Could not prepare the decoder for", copied));
  }
  codec_->thread_count = 0;
  codec_->pkt_timebase = stream_->time_base;
  const int opened = avcodec_open2(codec_, decoder, nullptr);
  if (opened < 0) {
    throw std::runtime_error(DescribeFailure("Could not open the decoder for", opened));
  }
}

bool VideoStreamReaderWithFfmpeg::ReadFrame(AVFrame* frame) {
  av_frame_unref(frame);
  while (true) {
    const int status = avcodec_receive_frame(codec_, frame);
    if (status == 0) {
      return true;
    }
    if (status == AVERROR_EOF) {
      return false;
    }
    if (status != AVERROR(EAGAIN)) {
      throw std::runtime_error(DescribeFailure("Could not decode", status));
    }
    SendNextPacket();
  }
}

std::int64_t VideoStreamReaderWithFfmpeg::CalculateRelativeTimestamp(const AVFrame& frame) const {
  if (frame.best_effort_timestamp == kNoTimestamp_) {
    return kNoTimestamp_;
  }
  return frame.best_effort_timestamp - start_offset_;
}

std::int64_t VideoStreamReaderWithFfmpeg::CalculateFrameDuration(const AVFrame& frame) const {
  if (frame.duration > 0) {
    return frame.duration;
  }
  const AVRational rate =
      stream_->avg_frame_rate.num > 0 ? stream_->avg_frame_rate : stream_->r_frame_rate;
  if (rate.num <= 0 || rate.den <= 0) {
    return 0;
  }
  return av_rescale_q(1, av_inv_q(rate), stream_->time_base);
}

std::string VideoStreamReaderWithFfmpeg::ErrorText(int code) {
  char text[AV_ERROR_MAX_STRING_SIZE] = {};
  av_strerror(code, text, sizeof(text));
  return std::string(text);
}

void VideoStreamReaderWithFfmpeg::OpenInput() {
  const std::string url = "file:" + core::io::PathTextConverter::Run(video_path_);
  const int opened = avformat_open_input(&format_, url.c_str(), nullptr, nullptr);
  if (opened < 0) {
    format_ = nullptr;
    throw std::runtime_error(DescribeFailure("Could not open", opened));
  }
  const int found = avformat_find_stream_info(format_, nullptr);
  if (found < 0) {
    throw std::runtime_error(DescribeFailure("Could not read the streams of", found));
  }
}

void VideoStreamReaderWithFfmpeg::FindVideoStream() {
  const int index = av_find_best_stream(format_, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
  if (index < 0) {
    throw std::runtime_error(core::io::PathTextConverter::Run(video_path_) +
                             " contains no video stream.");
  }
  for (unsigned int other = 0; other < format_->nb_streams; ++other) {
    if (static_cast<int>(other) != index) {
      format_->streams[other]->discard = AVDISCARD_ALL;
    }
  }
  stream_ = format_->streams[index];
  if (format_->start_time != kNoTimestamp_) {
    start_offset_ =
        av_rescale_q(format_->start_time, AVRational{1, AV_TIME_BASE}, stream_->time_base);
  }
}

void VideoStreamReaderWithFfmpeg::SendNextPacket() {
  if (is_input_done_) {
    avcodec_send_packet(codec_, nullptr);
    return;
  }
  while (true) {
    const int read = av_read_frame(format_, packet_);
    if (read < 0) {
      is_input_done_ = true;
      avcodec_send_packet(codec_, nullptr);
      return;
    }
    if (packet_->stream_index != stream_->index) {
      av_packet_unref(packet_);
      continue;
    }
    const int sent = avcodec_send_packet(codec_, packet_);
    av_packet_unref(packet_);
    if (sent < 0 && sent != AVERROR_INVALIDDATA) {
      throw std::runtime_error(DescribeFailure("Could not decode", sent));
    }
    return;
  }
}

void VideoStreamReaderWithFfmpeg::Close() {
  avcodec_free_context(&codec_);
  av_packet_free(&packet_);
  avformat_close_input(&format_);
}

VideoMetadata VideoStreamReaderWithFfmpeg::ReadMetadata() const {
  const AVCodecParameters& parameters = *stream_->codecpar;
  if (!IsFrameSide(parameters.width) || !IsFrameSide(parameters.height)) {
    throw std::runtime_error(core::io::PathTextConverter::Run(video_path_) +
                             " reports no valid video frame size.");
  }
  VideoMetadata metadata;
  metadata.set_codec_name(avcodec_get_name(parameters.codec_id));
  metadata.set_width(parameters.width);
  metadata.set_height(parameters.height);
  metadata.set_frame_rate(CalculateRate(stream_->avg_frame_rate, stream_->r_frame_rate));
  const double seconds_per_tick = av_q2d(stream_->time_base);
  if (stream_->duration != kNoTimestamp_) {
    metadata.set_duration(static_cast<double>(stream_->duration) * seconds_per_tick);
  } else if (format_->duration != kNoTimestamp_) {
    metadata.set_duration(static_cast<double>(format_->duration) /
                          static_cast<double>(AV_TIME_BASE));
  }
  if (stream_->start_time != kNoTimestamp_) {
    metadata.set_start_time(static_cast<double>(stream_->start_time) * seconds_per_tick);
  }
  metadata.set_frame_count(stream_->nb_frames > 0 ? stream_->nb_frames : 0);
  return metadata;
}

int VideoStreamReaderWithFfmpeg::ReadClockwiseQuarterTurns() const {
  const AVCodecParameters& parameters = *stream_->codecpar;
  const AVPacketSideData* side = av_packet_side_data_get(
      parameters.coded_side_data, parameters.nb_coded_side_data, AV_PKT_DATA_DISPLAYMATRIX);
  if (side == nullptr || side->size < static_cast<std::size_t>(kDisplayMatrixBytes_)) {
    return 0;
  }
  const double degrees = -av_display_rotation_get(reinterpret_cast<const int32_t*>(side->data));
  if (!std::isfinite(degrees)) {
    return 0;
  }
  const long turns = std::lround(degrees / kQuarterTurnDegrees_);
  return static_cast<int>(((turns % kQuarterTurnsPerRevolution_) + kQuarterTurnsPerRevolution_) %
                          kQuarterTurnsPerRevolution_);
}

std::string VideoStreamReaderWithFfmpeg::DescribeFailure(const std::string& what, int code) const {
  return what + " " + core::io::PathTextConverter::Run(video_path_) + ": " + ErrorText(code) + ".";
}

double VideoStreamReaderWithFfmpeg::CalculateRate(AVRational average, AVRational real) {
  if (average.num > 0 && average.den > 0) {
    return av_q2d(average);
  }
  if (real.num > 0 && real.den > 0) {
    return av_q2d(real);
  }
  return 0.0;
}

bool VideoStreamReaderWithFfmpeg::IsFrameSide(int side) {
  return side >= 1;
}

const std::string& VideoMetadata::codec_name() const {
  return codec_name_;
}

void VideoMetadata::set_codec_name(const std::string& codec_name) {
  codec_name_ = codec_name;
}

int VideoMetadata::width() const {
  return width_;
}

void VideoMetadata::set_width(int width) {
  width_ = width;
}

int VideoMetadata::height() const {
  return height_;
}

void VideoMetadata::set_height(int height) {
  height_ = height;
}

double VideoMetadata::frame_rate() const {
  return frame_rate_;
}

void VideoMetadata::set_frame_rate(double frame_rate) {
  frame_rate_ = frame_rate;
}

double VideoMetadata::duration() const {
  return duration_;
}

void VideoMetadata::set_duration(double duration) {
  duration_ = duration;
}

double VideoMetadata::start_time() const {
  return start_time_;
}

void VideoMetadata::set_start_time(double start_time) {
  start_time_ = start_time;
}

std::int64_t VideoMetadata::frame_count() const {
  return frame_count_;
}

void VideoMetadata::set_frame_count(std::int64_t frame_count) {
  frame_count_ = frame_count;
}

const VideoMetadata& VideoStreamReaderWithFfmpeg::Metadata() const {
  return metadata_;
}

int VideoStreamReaderWithFfmpeg::ClockwiseQuarterTurns() const {
  return clockwise_quarter_turns_;
}

}  // namespace phase::infrastructure::video

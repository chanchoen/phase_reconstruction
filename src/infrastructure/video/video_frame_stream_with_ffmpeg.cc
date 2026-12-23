#include "infrastructure/video/video_frame_stream_with_ffmpeg.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <vector>

#include "core/geometry/image/long_side_limit_size_calculator.h"
#include "core/geometry/image/rgb_image_quarter_turn_calculator.h"
#include "core/io/path/path_text_converter.h"

namespace phase::infrastructure::video {

VideoFrameStreamWithFfmpeg::VideoFrameStreamWithFfmpeg(
    const std::filesystem::path& video_path, const core::ports::VideoDecodingOptions& options)
    : options_(RequireOptions(options)),
      video_path_(RequireVideoFile(video_path)),
      reader_(video_path_),
      decoded_(StartDecoded(reader_.Metadata())),
      frame_(AllocateFrame()),
      pending_(AllocateFrame()) {
  reader_.OpenDecoder();
  clockwise_quarter_turns_ = reader_.ClockwiseQuarterTurns();
  if (options_.frames_per_second() > 0.0) {
    selection_.slot_duration = av_inv_q(av_d2q(options_.frames_per_second(), kMaxRateDenominator_));
  }
}

core::ports::VideoDecodingOptions VideoFrameStreamWithFfmpeg::RequireOptions(
    const core::ports::VideoDecodingOptions& options) {
  if (!std::isfinite(options.frames_per_second()) || options.frames_per_second() < 0.0) {
    throw std::invalid_argument("Frame extraction rate must be a finite value >= 0.");
  }
  if (options.every_nth() < 1) {
    throw std::invalid_argument("Frame extraction every_nth must be at least 1.");
  }
  if (options.frames_per_second() > 0.0 && options.every_nth() != 1) {
    throw std::invalid_argument("Choose either a frame rate or every_nth frame, not both.");
  }
  if (options.max_long_side() < 0) {
    throw std::invalid_argument("Frame extraction max_long_side must be >= 0 (0 keeps the size).");
  }
  return options;
}

std::filesystem::path VideoFrameStreamWithFfmpeg::RequireVideoFile(
    const std::filesystem::path& video_path) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(video_path, error)) {
    throw std::invalid_argument("Video file " + core::io::PathTextConverter::Run(video_path) +
                                " does not exist.");
  }
  return video_path;
}

domain::frame::CaptureSet VideoFrameStreamWithFfmpeg::StartDecoded(const VideoMetadata& metadata) {
  domain::frame::CaptureSet decoded;
  decoded.set_width(metadata.width());
  decoded.set_height(metadata.height());
  decoded.set_frame_rate(metadata.frame_rate());
  decoded.set_frame_count(metadata.frame_count());
  decoded.set_start_time(metadata.start_time());
  return decoded;
}

domain::frame::CaptureSet VideoFrameStreamWithFfmpeg::Decoded() const {
  return decoded_;
}

std::optional<domain::frame::SourceFrame> VideoFrameStreamWithFfmpeg::Next(
    std::stop_token stop_token) {
  while (!is_finished_ && !stop_token.stop_requested()) {
    if (!reader_.ReadFrame(frame_.get())) {
      return Finish();
    }
    std::optional<domain::frame::SourceFrame> selected =
        options_.frames_per_second() > 0.0 ? SelectAtRate() : SelectEveryNth();
    if (selected.has_value()) {
      return selected;
    }
  }
  return std::nullopt;
}

std::optional<domain::frame::SourceFrame> VideoFrameStreamWithFfmpeg::Finish() {
  is_finished_ = true;
  std::optional<domain::frame::SourceFrame> last = FinishAtRate();
  if (decoded_.timestamps().empty()) {
    throw std::runtime_error("No frames could be decoded from " +
                             core::io::PathTextConverter::Run(video_path_) + ".");
  }
  return last;
}

std::optional<domain::frame::SourceFrame> VideoFrameStreamWithFfmpeg::SelectEveryNth() {
  if (read_count_++ % options_.every_nth() != 0) {
    return std::nullopt;
  }
  return HandOut(*frame_,
                 CalculateSeconds(reader_.CalculateRelativeTimestamp(*frame_), reader_.TimeBase()));
}

std::optional<domain::frame::SourceFrame> VideoFrameStreamWithFfmpeg::SelectAtRate() {
  const std::int64_t timestamp = reader_.CalculateRelativeTimestamp(*frame_);
  if (timestamp == VideoStreamReaderWithFfmpeg::kNoTimestamp_) {
    return std::nullopt;
  }
  const std::int64_t slot = CalculateSlot(timestamp, reader_.TimeBase(), selection_.slot_duration);
  if (!selection_.has_slot) {
    selection_.next_slot = slot;
    selection_.has_slot = true;
  }
  std::optional<domain::frame::SourceFrame> selected;
  if (selection_.has_pending && slot > selection_.next_slot) {
    selected = HandOut(
        *pending_, static_cast<double>(selection_.next_slot) * av_q2d(selection_.slot_duration));
    selection_.next_slot = std::max(selection_.next_slot + 1, slot);
  }
  selection_.pending_end = timestamp + reader_.CalculateFrameDuration(*frame_);
  av_frame_unref(pending_.get());
  av_frame_move_ref(pending_.get(), frame_.get());
  selection_.has_pending = true;
  return selected;
}

std::optional<domain::frame::SourceFrame> VideoFrameStreamWithFfmpeg::FinishAtRate() {
  if (!selection_.has_pending ||
      selection_.next_slot >=
          CalculateSlot(selection_.pending_end, reader_.TimeBase(), selection_.slot_duration)) {
    return std::nullopt;
  }
  return HandOut(*pending_,
                 static_cast<double>(selection_.next_slot) * av_q2d(selection_.slot_duration));
}

std::int64_t VideoFrameStreamWithFfmpeg::CalculateSlot(std::int64_t timestamp, AVRational time_base,
                                                       AVRational slot_duration) {
  return av_rescale_q_rnd(timestamp, time_base, slot_duration,
                          static_cast<AVRounding>(AV_ROUND_NEAR_INF | AV_ROUND_PASS_MINMAX));
}

domain::frame::SourceFrame VideoFrameStreamWithFfmpeg::HandOut(const AVFrame& frame,
                                                               double timestamp) {
  const bool is_sideways = clockwise_quarter_turns_ % 2 == 1;
  const int source_width = is_sideways ? frame.height : frame.width;
  const int source_height = is_sideways ? frame.width : frame.height;
  const std::pair<int, int> upright = core::geometry::LongSideLimitSizeCalculator::Run(
      source_width, source_height, options_.max_long_side());
  const domain::frame::RgbImage image = core::geometry::RgbImageQuarterTurnCalculator::Run(
      converter_.Convert(frame, is_sideways ? upright.second : upright.first,
                         is_sideways ? upright.first : upright.second),
      clockwise_quarter_turns_);
  const std::size_t position = decoded_.timestamps().size();
  const double time = CalculateTimestamp(timestamp, position);
  decoded_.source_frame_indices().push_back(CalculateSourceIndex(time, position));
  decoded_.timestamps().push_back(time);
  domain::frame::SourceFrame handed_out;
  handed_out.set_index(static_cast<int>(position));
  handed_out.set_timestamp(time);
  handed_out.set_source_width(source_width);
  handed_out.set_source_height(source_height);
  handed_out.set_image(std::make_shared<const domain::frame::RgbImage>(image));
  return handed_out;
}

double VideoFrameStreamWithFfmpeg::CalculateSeconds(std::int64_t timestamp, AVRational time_base) {
  if (timestamp == VideoStreamReaderWithFfmpeg::kNoTimestamp_) {
    return std::numeric_limits<double>::quiet_NaN();
  }
  return static_cast<double>(timestamp) * av_q2d(time_base);
}

double VideoFrameStreamWithFfmpeg::CalculateTimestamp(double reported, std::size_t position) const {
  if (!std::isnan(reported)) {
    return reported;
  }
  const double effective_rate = options_.frames_per_second() > 0.0
                                    ? options_.frames_per_second()
                                    : decoded_.frame_rate() / options_.every_nth();
  return effective_rate > 0.0 ? static_cast<double>(position) / effective_rate
                              : static_cast<double>(position);
}

std::int64_t VideoFrameStreamWithFfmpeg::CalculateSourceIndex(double timestamp,
                                                              std::size_t position) const {
  std::int64_t index = static_cast<std::int64_t>(position);
  if (options_.frames_per_second() <= 0.0) {
    index *= static_cast<std::int64_t>(options_.every_nth());
  } else if (decoded_.frame_rate() > 0.0 && std::isfinite(timestamp)) {
    index = std::llround((timestamp - decoded_.start_time()) * decoded_.frame_rate());
  }
  const std::vector<std::int64_t>& indices = decoded_.source_frame_indices();
  return std::max(index, indices.empty() ? std::int64_t{0} : indices.back() + 1);
}

void VideoFrameStreamWithFfmpeg::FreeFrame(AVFrame* frame) {
  av_frame_free(&frame);
}

VideoFrameStreamWithFfmpeg::FramePointer VideoFrameStreamWithFfmpeg::AllocateFrame() {
  FramePointer frame(av_frame_alloc(), &FreeFrame);
  if (frame == nullptr) {
    throw std::runtime_error("Out of memory while decoding a video.");
  }
  return frame;
}

}  // namespace phase::infrastructure::video

#include "apps/library/video_frame_stream_with_image_sequence.h"

#include <cstdint>

#include "apps/library/image_sequence_source_frame_converter.h"

namespace phase::apps::library {

VideoFrameStreamWithImageSequence::VideoFrameStreamWithImageSequence(const ImageSequence& frames,
                                                                     double frames_per_second)
    : frames_(frames), frames_per_second_(frames_per_second) {}

std::optional<domain::frame::SourceFrame> VideoFrameStreamWithImageSequence::Next(
    std::stop_token stop_token) {
  while (next_index_ < frames_.size() && !stop_token.stop_requested()) {
    const std::size_t index = next_index_++;
    std::optional<domain::frame::SourceFrame> frame =
        ImageSequenceSourceFrameConverter::Run(frames_, index);
    if (!frame.has_value()) {
      continue;
    }
    frame->set_timestamp(static_cast<double>(index) / frames_per_second_);
    ++decoded_frame_count_;
    return frame;
  }
  return std::nullopt;
}

domain::frame::CaptureSet VideoFrameStreamWithImageSequence::Decoded() const {
  domain::frame::CaptureSet decoded;
  decoded.set_frame_rate(frames_per_second_);
  decoded.set_frame_count(static_cast<std::int64_t>(decoded_frame_count_));
  return decoded;
}

}  // namespace phase::apps::library

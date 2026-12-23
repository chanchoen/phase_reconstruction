#ifndef APPS_LIBRARY_VIDEO_FRAME_STREAM_WITH_IMAGE_SEQUENCE_H_
#define APPS_LIBRARY_VIDEO_FRAME_STREAM_WITH_IMAGE_SEQUENCE_H_

#include <cstddef>
#include <optional>
#include <stop_token>

#include "core/ports/input/video_frame_stream.h"
#include "domain/frame/capture_set.h"
#include "domain/frame/source_frame.h"
#include "phase/image_sequence.h"

namespace phase::apps::library {

class VideoFrameStreamWithImageSequence final : public core::ports::VideoFrameStream {
 public:
  VideoFrameStreamWithImageSequence(const ImageSequence& frames, double frames_per_second);

  std::optional<domain::frame::SourceFrame> Next(std::stop_token stop_token) override;
  domain::frame::CaptureSet Decoded() const override;

 private:
  const ImageSequence& frames_;
  double frames_per_second_ = 0.0;
  std::size_t next_index_ = 0;
  std::size_t decoded_frame_count_ = 0;
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_VIDEO_FRAME_STREAM_WITH_IMAGE_SEQUENCE_H_

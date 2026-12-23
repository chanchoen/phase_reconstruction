#ifndef CORE_PORTS_INPUT_VIDEO_FRAME_STREAM_H_
#define CORE_PORTS_INPUT_VIDEO_FRAME_STREAM_H_

#include <optional>
#include <stop_token>

#include "domain/frame/capture_set.h"
#include "domain/frame/source_frame.h"

namespace phase::core::ports {

class VideoFrameStream {
 public:
  virtual ~VideoFrameStream() = default;

  virtual std::optional<domain::frame::SourceFrame> Next(std::stop_token stop_token) = 0;
  virtual domain::frame::CaptureSet Decoded() const = 0;

 protected:
  VideoFrameStream() = default;
  VideoFrameStream(const VideoFrameStream&) = default;
  VideoFrameStream& operator=(const VideoFrameStream&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_INPUT_VIDEO_FRAME_STREAM_H_

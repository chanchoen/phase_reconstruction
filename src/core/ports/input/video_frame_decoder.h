#ifndef CORE_PORTS_INPUT_VIDEO_FRAME_DECODER_H_
#define CORE_PORTS_INPUT_VIDEO_FRAME_DECODER_H_

#include <filesystem>
#include <memory>
#include <string>

#include "core/ports/input/video_frame_stream.h"
#include "domain/capability/capability_probe.h"

namespace phase::core::ports {

class VideoDecodingOptions {
 public:
  double frames_per_second() const;
  void set_frames_per_second(double frames_per_second);
  int every_nth() const;
  void set_every_nth(int every_nth);
  int max_long_side() const;
  void set_max_long_side(int max_long_side);

 private:
  double frames_per_second_ = 0.0;
  int every_nth_ = 1;
  int max_long_side_ = 0;
};

class VideoFrameDecoder {
 public:
  virtual ~VideoFrameDecoder() = default;

  virtual std::string ToolVersion() = 0;

  virtual domain::capability::CapabilityProbe ProbeCapability() = 0;

  virtual std::unique_ptr<VideoFrameStream> Open(const std::filesystem::path& video_path,
                                                 const VideoDecodingOptions& options) = 0;

 protected:
  VideoFrameDecoder() = default;
  VideoFrameDecoder(const VideoFrameDecoder&) = default;
  VideoFrameDecoder& operator=(const VideoFrameDecoder&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_INPUT_VIDEO_FRAME_DECODER_H_

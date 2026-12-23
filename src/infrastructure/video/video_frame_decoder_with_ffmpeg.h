#ifndef INFRASTRUCTURE_VIDEO_VIDEO_FRAME_DECODER_WITH_FFMPEG_H_
#define INFRASTRUCTURE_VIDEO_VIDEO_FRAME_DECODER_WITH_FFMPEG_H_

#include <filesystem>
#include <memory>
#include <string>

#include "core/ports/input/video_frame_decoder.h"

namespace phase::infrastructure::video {

class VideoFrameDecoderWithFfmpeg final : public core::ports::VideoFrameDecoder {
 public:
  std::string ToolVersion() override;
  domain::capability::CapabilityProbe ProbeCapability() override;
  std::unique_ptr<core::ports::VideoFrameStream> Open(
      const std::filesystem::path& video_path,
      const core::ports::VideoDecodingOptions& options) override;

 private:
  static std::string LibraryVersion();
};

}  // namespace phase::infrastructure::video

#endif  // INFRASTRUCTURE_VIDEO_VIDEO_FRAME_DECODER_WITH_FFMPEG_H_

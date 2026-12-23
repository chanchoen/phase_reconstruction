#include "infrastructure/video/video_frame_decoder_with_ffmpeg.h"

#include "wrapped_external/ffmpeg_include.h"

#include "infrastructure/video/video_frame_stream_with_ffmpeg.h"

namespace phase::infrastructure::video {

domain::capability::CapabilityProbe VideoFrameDecoderWithFfmpeg::ProbeCapability() {
  domain::capability::CapabilityProbe probe;
  probe.set_id(domain::capability::CapabilityProbe::kFfmpeg_);
  probe.set_version(LibraryVersion());
  return probe;
}

std::string VideoFrameDecoderWithFfmpeg::ToolVersion() {
  return "ffmpeg " + LibraryVersion();
}

std::unique_ptr<core::ports::VideoFrameStream> VideoFrameDecoderWithFfmpeg::Open(
    const std::filesystem::path& video_path, const core::ports::VideoDecodingOptions& options) {
  return std::make_unique<VideoFrameStreamWithFfmpeg>(video_path, options);
}

std::string VideoFrameDecoderWithFfmpeg::LibraryVersion() {
  return std::string(av_version_info()) + " (libavcodec " +
         std::to_string(AV_VERSION_MAJOR(avcodec_version())) + "." +
         std::to_string(AV_VERSION_MINOR(avcodec_version())) + ")";
}

}  // namespace phase::infrastructure::video

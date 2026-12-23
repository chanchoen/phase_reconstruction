#include "apps/cli/video_frame_reader.h"

#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

#include "core/io/path/path_text_converter.h"
#include "core/module/input/video_keyframe_capture_set_converter.h"
#include "infrastructure/video/video_frame_decoder_with_ffmpeg.h"

namespace phase::apps::cli {

std::optional<domain::frame::CaptureSet> VideoFrameReader::Run(
    const core::module::VideoKeyframeRequest& request, core::cache::ViewImageCache& cache,
    std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(request.video_path(), error)) {
    throw std::runtime_error("The video file '" +
                             core::io::PathTextConverter::Run(request.video_path()) +
                             "' does not exist.");
  }
  infrastructure::video::VideoFrameDecoderWithFfmpeg decoder;
  const core::module::VideoKeyframeResult flow = core::module::VideoKeyframeFlow::Run(
      decoder, cache, request, stop_token, std::move(progress));
  if (flow.is_stopped()) {
    return std::nullopt;
  }
  if (flow.keyframes().has_value() &&
      flow.keyframes()->failure() != core::module::KeyframeExtractionFailure::kNone) {
    throw std::runtime_error("Keyframe selection failed (code " +
                             std::to_string(static_cast<int>(flow.keyframes()->failure())) + ").");
  }
  const std::shared_ptr<domain::frame::CaptureSet> frames =
      core::module::VideoKeyframeCaptureSetConverter::Run(flow);
  if (frames->views().empty()) {
    throw std::runtime_error("No usable frames in '" +
                             core::io::PathTextConverter::Run(request.video_path()) + "'.");
  }
  return std::move(*frames);
}

}  // namespace phase::apps::cli

#include "phase/video_keyframe_selector.h"

#include <stdexcept>
#include <string>

#include "apps/library/video_frame_stream_with_image_sequence.h"
#include "core/cache/view_image_cache.h"
#include "core/module/input/keyframe_extractor.h"

namespace phase {

std::optional<std::vector<std::size_t>> VideoKeyframeSelector::Run(const ImageSequence& frames,
                                                                   std::stop_token stop_token) {
  apps::library::VideoFrameStreamWithImageSequence stream(frames, kFramesPerSecond_);
  core::cache::ViewImageCache view_image_cache;
  const core::module::KeyframeExtractionResult extraction = core::module::KeyframeExtractor::Run(
      stream, view_image_cache, core::module::KeyframeExtractionOptions(), stop_token);
  if (stop_token.stop_requested()) {
    return std::nullopt;
  }
  if (extraction.failure() != core::module::KeyframeExtractionFailure::kNone) {
    throw std::runtime_error("Keyframe selection failed (code " +
                             std::to_string(static_cast<int>(extraction.failure())) + ").");
  }
  std::vector<std::size_t> keyframe_indices;
  for (const auto& keyframe : extraction.keyframes()) {
    keyframe_indices.push_back(static_cast<std::size_t>(keyframe.record().index()));
  }
  return keyframe_indices;
}

}  // namespace phase

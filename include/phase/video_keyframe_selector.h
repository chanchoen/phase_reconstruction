#ifndef PHASE_VIDEO_KEYFRAME_SELECTOR_H_
#define PHASE_VIDEO_KEYFRAME_SELECTOR_H_

#include <cstddef>
#include <optional>
#include <stop_token>
#include <vector>

#include "phase/image_sequence.h"

namespace phase {

class VideoKeyframeSelector {
 public:
  static std::optional<std::vector<std::size_t>> Run(const ImageSequence& frames,
                                                     std::stop_token stop_token);

  static constexpr double kFramesPerSecond_ = 10.0;
};

}  // namespace phase

#endif  // PHASE_VIDEO_KEYFRAME_SELECTOR_H_

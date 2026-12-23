#ifndef APPS_CLI_VIDEO_FRAME_READER_H_
#define APPS_CLI_VIDEO_FRAME_READER_H_

#include <memory>
#include <optional>
#include <stop_token>

#include "core/cache/view_image_cache.h"
#include "core/module/input/video_keyframe_flow.h"
#include "core/ports/common/progress_reporter.h"
#include "domain/frame/capture_set.h"

namespace phase::apps::cli {

class VideoFrameReader {
 public:
  static std::optional<domain::frame::CaptureSet> Run(
      const core::module::VideoKeyframeRequest& request, core::cache::ViewImageCache& cache,
      std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token);
};

}  // namespace phase::apps::cli

#endif  // APPS_CLI_VIDEO_FRAME_READER_H_

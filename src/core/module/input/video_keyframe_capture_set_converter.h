#ifndef CORE_MODULE_INPUT_VIDEO_KEYFRAME_CAPTURE_SET_CONVERTER_H_
#define CORE_MODULE_INPUT_VIDEO_KEYFRAME_CAPTURE_SET_CONVERTER_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

#include "core/module/input/video_keyframe_flow.h"
#include "domain/frame/capture_set.h"
#include "domain/frame/view_image_source.h"

namespace phase::core::module {

class VideoKeyframeCaptureSetConverter {
 public:
  static std::shared_ptr<domain::frame::CaptureSet> Run(const VideoKeyframeResult& result);

 private:
  static void AddFrame(std::size_t position,
                       std::shared_ptr<const domain::frame::ViewImageSource> source,
                       const domain::frame::CaptureSet& decoded, domain::frame::CaptureSet* frames);
  static std::string CalculateFrameName(std::int64_t source_frame_index);

  static constexpr const char* kFrameNamePrefix_ = "frame_";
  static constexpr int kFrameNameDigits_ = 6;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_INPUT_VIDEO_KEYFRAME_CAPTURE_SET_CONVERTER_H_

#ifndef CORE_MODULE_INPUT_SOURCE_FRAME_DESCRIPTION_CONVERTER_H_
#define CORE_MODULE_INPUT_SOURCE_FRAME_DESCRIPTION_CONVERTER_H_

#include "domain/frame/source_frame.h"
#include "domain/frame/view_image_source.h"

namespace phase::core::module {

class SourceFrameDescriptionConverter {
 public:
  static domain::frame::ViewImageSource Run(const domain::frame::SourceFrame& frame);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_INPUT_SOURCE_FRAME_DESCRIPTION_CONVERTER_H_

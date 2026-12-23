#include "core/module/input/source_frame_description_converter.h"

namespace phase::core::module {

domain::frame::ViewImageSource SourceFrameDescriptionConverter::Run(
    const domain::frame::SourceFrame& frame) {
  domain::frame::ViewImageSource description;
  description.set_decoded_width(frame.source_width());
  description.set_decoded_height(frame.source_height());
  return description;
}

}  // namespace phase::core::module

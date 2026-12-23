#include "core/io/image/unreadable_view_image_text_converter.h"

namespace phase::core::io {

std::string UnreadableViewImageTextConverter::Run(const domain::frame::ViewImageSource& source) {
  return "The image of a view (" + std::to_string(source.width()) + " x " +
         std::to_string(source.height()) +
         " px) is no longer in the engine's image store; run Pose Solve (or the import) again.";
}

}  // namespace phase::core::io

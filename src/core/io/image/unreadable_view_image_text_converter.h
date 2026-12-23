#ifndef CORE_IO_IMAGE_UNREADABLE_VIEW_IMAGE_TEXT_CONVERTER_H_
#define CORE_IO_IMAGE_UNREADABLE_VIEW_IMAGE_TEXT_CONVERTER_H_

#include <string>

#include "domain/frame/view_image_source.h"

namespace phase::core::io {

class UnreadableViewImageTextConverter {
 public:
  static std::string Run(const domain::frame::ViewImageSource& source);
};

}  // namespace phase::core::io

#endif  // CORE_IO_IMAGE_UNREADABLE_VIEW_IMAGE_TEXT_CONVERTER_H_

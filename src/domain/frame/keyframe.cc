#include "domain/frame/keyframe.h"

#include <utility>

namespace phase::domain::frame {

bool Keyframe::IsValid() const {
  return record_.IsValid() && image_source_ != nullptr;
}

const FrameRecord& Keyframe::record() const {
  return record_;
}

FrameRecord& Keyframe::record() {
  return record_;
}

void Keyframe::set_record(const FrameRecord& record) {
  record_ = record;
}

const std::shared_ptr<const ViewImageSource>& Keyframe::image_source() const {
  return image_source_;
}

void Keyframe::set_image_source(std::shared_ptr<const ViewImageSource> image_source) {
  image_source_ = std::move(image_source);
}

}  // namespace phase::domain::frame

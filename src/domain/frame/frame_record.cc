#include "domain/frame/frame_record.h"

#include <cmath>

namespace phase::domain::frame {

bool FrameRecord::IsValid() const {
  return index_ >= 0 && std::isfinite(timestamp_) && std::isfinite(sharpness_) &&
         sharpness_ >= 0.0f && std::isfinite(difference_to_keyframe_) &&
         difference_to_keyframe_ >= 0.0f;
}

int FrameRecord::index() const {
  return index_;
}

void FrameRecord::set_index(int index) {
  index_ = index;
}

double FrameRecord::timestamp() const {
  return timestamp_;
}

void FrameRecord::set_timestamp(double timestamp) {
  timestamp_ = timestamp;
}

float FrameRecord::sharpness() const {
  return sharpness_;
}

void FrameRecord::set_sharpness(float sharpness) {
  sharpness_ = sharpness;
}

float FrameRecord::difference_to_keyframe() const {
  return difference_to_keyframe_;
}

void FrameRecord::set_difference_to_keyframe(float difference_to_keyframe) {
  difference_to_keyframe_ = difference_to_keyframe;
}

}  // namespace phase::domain::frame

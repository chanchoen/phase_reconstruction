#include "core/module/input/stored_long_side_calculator.h"

#include <algorithm>

#include "domain/frame/stored_image_size_policy.h"

namespace phase::core::module {

int StoredLongSideCalculator::Run(int requested_long_side) {
  constexpr int kLimit = domain::frame::StoredImageSizePolicy::kMaxLongSide_;
  return requested_long_side == 0 ? kLimit : std::min(requested_long_side, kLimit);
}

}  // namespace phase::core::module

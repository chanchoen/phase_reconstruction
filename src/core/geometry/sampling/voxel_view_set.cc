#include "core/geometry/sampling/voxel_view_set.h"

#include <algorithm>
#include <iterator>

namespace phase::core::geometry {

bool VoxelViewSet::AddView(int view, std::size_t max_view_count) {
  const auto counted = views_.begin() + static_cast<std::ptrdiff_t>(view_count_);
  if (view_count_ >= std::min(max_view_count, kMaxViewCount_) ||
      std::find(views_.begin(), counted, view) != counted) {
    return false;
  }
  views_[view_count_] = view;
  ++view_count_;
  return true;
}

std::size_t VoxelViewSet::view_count() const {
  return view_count_;
}

}  // namespace phase::core::geometry

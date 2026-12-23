#ifndef CORE_GEOMETRY_SAMPLING_VOXEL_VIEW_SET_H_
#define CORE_GEOMETRY_SAMPLING_VOXEL_VIEW_SET_H_

#include <array>
#include <cstddef>

namespace phase::core::geometry {

class VoxelViewSet {
 public:
  bool AddView(int view, std::size_t max_view_count);
  std::size_t view_count() const;

  static constexpr std::size_t kMaxViewCount_ = 4;

 private:
  std::array<int, kMaxViewCount_> views_ = {};
  std::size_t view_count_ = 0;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_VOXEL_VIEW_SET_H_

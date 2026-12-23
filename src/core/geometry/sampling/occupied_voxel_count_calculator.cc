#include "core/geometry/sampling/occupied_voxel_count_calculator.h"

#include "wrapped_external/spatial_hash_include.h"

namespace phase::core::geometry {

std::size_t OccupiedVoxelCountCalculator::Run(const Eigen::MatrixXf& points, float voxel_size) {
  const spatial_hash::IndexGrid grid(voxel_size);
  spatial_hash::IndexSet voxels;
  for (Eigen::Index row = 0; row < points.rows(); ++row) {
    voxels.insert(grid.toIndex(points.row(row).transpose()));
  }
  return voxels.size();
}

}  // namespace phase::core::geometry

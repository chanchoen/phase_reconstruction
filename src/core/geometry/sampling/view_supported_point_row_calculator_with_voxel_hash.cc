#include "core/geometry/sampling/view_supported_point_row_calculator_with_voxel_hash.h"

#include <algorithm>
#include <cmath>

#include "wrapped_external/spatial_hash_include.h"

#include "core/geometry/sampling/voxel_view_set.h"

namespace phase::core::geometry {

std::vector<Eigen::Index> ViewSupportedPointRowCalculatorWithVoxelHash::Run(
    const Eigen::MatrixXf& positions, const Eigen::VectorXi& view_indices, float voxel_size,
    std::size_t min_view_count) {
  std::vector<Eigen::Index> rows;
  if (!IsValidInput(positions, view_indices, voxel_size)) {
    return rows;
  }
  const std::size_t required_view_count = std::min(min_view_count, VoxelViewSet::kMaxViewCount_);
  const spatial_hash::IndexGrid grid(voxel_size);
  spatial_hash::IndexHashMap<VoxelViewSet> cells;
  for (Eigen::Index row = 0; row < positions.rows(); ++row) {
    cells[grid.toIndex(positions.row(row).transpose())].AddView(view_indices(row),
                                                                required_view_count);
  }
  for (Eigen::Index row = 0; row < positions.rows(); ++row) {
    if (cells[grid.toIndex(positions.row(row).transpose())].view_count() >= required_view_count) {
      rows.push_back(row);
    }
  }
  return rows;
}

bool ViewSupportedPointRowCalculatorWithVoxelHash::IsValidInput(const Eigen::MatrixXf& positions,
                                                                const Eigen::VectorXi& view_indices,
                                                                float voxel_size) {
  return positions.rows() > 0 && positions.cols() == 3 && view_indices.size() == positions.rows() &&
         voxel_size > 0.0f && std::isfinite(voxel_size);
}

}  // namespace phase::core::geometry

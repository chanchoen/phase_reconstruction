#include "core/geometry/sampling/view_point_selector_with_voxel_hash.h"

#include <cmath>

#include "wrapped_external/spatial_hash_include.h"

#include "core/geometry/sampling/occupied_voxel_count_calculator.h"
#include "core/geometry/sampling/voxel_view_set.h"

namespace phase::core::geometry {

const std::vector<Eigen::Index>& ViewPointSelection::rows() const {
  return rows_;
}

std::vector<Eigen::Index>& ViewPointSelection::rows() {
  return rows_;
}

void ViewPointSelection::set_rows(const std::vector<Eigen::Index>& rows) {
  rows_ = rows;
}

float ViewPointSelection::voxel_size() const {
  return voxel_size_;
}

void ViewPointSelection::set_voxel_size(float voxel_size) {
  voxel_size_ = voxel_size;
}

ViewPointSelection ViewPointSelectorWithVoxelHash::Run(const Eigen::MatrixXf& positions,
                                                       const Eigen::VectorXi& views,
                                                       float voxel_size,
                                                       std::size_t max_voxel_count) {
  ViewPointSelection selection;
  selection.set_voxel_size(voxel_size);
  if (!IsValidInput(positions, views, voxel_size)) {
    return selection;
  }
  selection.set_voxel_size(CalculateVoxelSize(positions, voxel_size, max_voxel_count));
  selection.rows() = SelectViewsPerVoxel(positions, views, selection.voxel_size());
  return selection;
}

bool ViewPointSelectorWithVoxelHash::IsValidInput(const Eigen::MatrixXf& positions,
                                                  const Eigen::VectorXi& views, float voxel_size) {
  return positions.rows() > 0 && positions.cols() == 3 && views.size() == positions.rows() &&
         voxel_size > 0.0f && std::isfinite(voxel_size);
}

float ViewPointSelectorWithVoxelHash::CalculateVoxelSize(const Eigen::MatrixXf& positions,
                                                         float voxel_size,
                                                         std::size_t max_voxel_count) {
  float size = voxel_size;
  for (int growth = 0; growth < kMaxGrowthCount_ &&
                       OccupiedVoxelCountCalculator::Run(positions, size) > max_voxel_count;
       ++growth) {
    size *= kVoxelGrowth_;
  }
  return size;
}

std::vector<Eigen::Index> ViewPointSelectorWithVoxelHash::SelectViewsPerVoxel(
    const Eigen::MatrixXf& positions, const Eigen::VectorXi& views, float voxel_size) {
  const spatial_hash::IndexGrid grid(voxel_size);
  spatial_hash::IndexHashMap<VoxelViewSet> cells;
  std::vector<Eigen::Index> rows;
  for (Eigen::Index row = 0; row < positions.rows(); ++row) {
    if (cells[grid.toIndex(positions.row(row).transpose())].AddView(views(row),
                                                                    VoxelViewSet::kMaxViewCount_)) {
      rows.push_back(row);
    }
  }
  return rows;
}

}  // namespace phase::core::geometry

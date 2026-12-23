#include "core/geometry/sampling/point_budget_selector_with_voxel_hash.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "wrapped_external/spatial_hash_include.h"

#include "core/geometry/statistics/median_calculator.h"
#include "core/geometry/subset_selection/evenly_spaced_index_calculator.h"

namespace phase::core::geometry {

const std::vector<Eigen::Index>& PointBudgetSelection::rows() const {
  return rows_;
}

std::vector<Eigen::Index>& PointBudgetSelection::rows() {
  return rows_;
}

void PointBudgetSelection::set_rows(const std::vector<Eigen::Index>& rows) {
  rows_ = rows;
}

float PointBudgetSelection::voxel_size() const {
  return voxel_size_;
}

void PointBudgetSelection::set_voxel_size(float voxel_size) {
  voxel_size_ = voxel_size;
}

PointBudgetSelection PointBudgetSelectorWithVoxelHash::Run(const Eigen::MatrixXf& fixed_points,
                                                           const Eigen::MatrixXf& candidates,
                                                           Eigen::Index budget,
                                                           float start_voxel_size) {
  PointBudgetSelection selection;
  selection.set_voxel_size(start_voxel_size);
  if (!IsValidInput(fixed_points, candidates, budget, start_voxel_size)) {
    return selection;
  }
  const std::size_t room = static_cast<std::size_t>(budget - fixed_points.rows());
  std::vector<Eigen::Index>& selected_rows = selection.rows();
  selected_rows = SelectOnePerVoxel(fixed_points, candidates, start_voxel_size);
  if (selected_rows.size() <= room) {
    return selection;
  }
  const float voxel_size =
      CalculateVoxelSizeWithinBudget(fixed_points, candidates, room, start_voxel_size);
  const std::vector<Eigen::Index> rows = SelectOnePerVoxel(fixed_points, candidates, voxel_size);
  selection.set_voxel_size(voxel_size);
  selected_rows.clear();
  for (const std::size_t kept : EvenlySpacedIndexCalculator::Run(rows.size(), room)) {
    selected_rows.push_back(rows[kept]);
  }
  return selection;
}

bool PointBudgetSelectorWithVoxelHash::IsValidInput(const Eigen::MatrixXf& fixed_points,
                                                    const Eigen::MatrixXf& candidates,
                                                    Eigen::Index budget, float start_voxel_size) {
  return budget > fixed_points.rows() && candidates.rows() > 0 && candidates.cols() == 3 &&
         (fixed_points.rows() == 0 || fixed_points.cols() == 3) && start_voxel_size > 0.0f &&
         std::isfinite(start_voxel_size);
}

float PointBudgetSelectorWithVoxelHash::CalculateVoxelSizeWithinBudget(
    const Eigen::MatrixXf& fixed_points, const Eigen::MatrixXf& candidates, std::size_t room,
    float start_voxel_size) {
  float low = start_voxel_size;
  float high = start_voxel_size * kVoxelGrowthLimit_;
  for (int round = 0; round < kSearchRoundCount_; ++round) {
    const float middle = std::sqrt(low * high);
    if (SelectOnePerVoxel(fixed_points, candidates, middle).size() > room) {
      low = middle;
    } else {
      high = middle;
    }
  }
  return high;
}

std::vector<Eigen::Index> PointBudgetSelectorWithVoxelHash::SelectOnePerVoxel(
    const Eigen::MatrixXf& fixed_points, const Eigen::MatrixXf& candidates, float voxel_size) {
  const spatial_hash::IndexGrid grid(voxel_size);
  spatial_hash::IndexHashMap<Cell> cells;
  for (Eigen::Index row = 0; row < fixed_points.rows(); ++row) {
    Cell& cell = cells[grid.toIndex(fixed_points.row(row).transpose())];
    cell.is_fixed = true;
    cell.point_count += 1;
  }
  for (Eigen::Index row = 0; row < candidates.rows(); ++row) {
    Cell& cell = cells[grid.toIndex(candidates.row(row).transpose())];
    if (cell.first_candidate < 0) {
      cell.first_candidate = row;
    }
    cell.point_count += 1;
  }
  std::vector<float> free_counts;
  for (const auto& entry : cells) {
    if (!entry.second.is_fixed) {
      free_counts.push_back(static_cast<float>(entry.second.point_count));
    }
  }
  if (free_counts.empty()) {
    return std::vector<Eigen::Index>();
  }
  const float support = kSupportShare_ * MedianCalculator::Run(std::move(free_counts));
  std::vector<Eigen::Index> rows;
  for (const auto& entry : cells) {
    if (!entry.second.is_fixed && static_cast<float>(entry.second.point_count) >= support) {
      rows.push_back(entry.second.first_candidate);
    }
  }
  std::sort(rows.begin(), rows.end());
  return rows;
}

}  // namespace phase::core::geometry

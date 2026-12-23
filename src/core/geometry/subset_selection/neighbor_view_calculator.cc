#include "core/geometry/subset_selection/neighbor_view_calculator.h"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "core/geometry/statistics/median_calculator.h"

namespace phase::core::geometry {

std::vector<std::vector<std::size_t>> NeighborViewCalculator::Run(
    const std::vector<domain::frame::PinholeCamera>& cameras, std::size_t neighbor_count) {
  std::vector<Eigen::Vector3f> centers;
  std::vector<Eigen::Vector3f> directions;
  centers.reserve(cameras.size());
  directions.reserve(cameras.size());
  for (const auto& camera : cameras) {
    centers.push_back(camera.CenterInWorld());
    directions.push_back(camera.rotation_camera_from_world().row(kViewAxis_).transpose());
  }
  const float spread = std::max(CalculateSpread(centers), kMinSpread_);
  std::vector<std::vector<std::size_t>> neighbors(cameras.size());
  for (std::size_t view_index = 0; view_index < cameras.size(); ++view_index) {
    neighbors[view_index] =
        SelectNearestViews(centers, directions, view_index, spread, neighbor_count);
  }
  return neighbors;
}

std::vector<std::size_t> NeighborViewCalculator::SelectNearestViews(
    const std::vector<Eigen::Vector3f>& centers, const std::vector<Eigen::Vector3f>& directions,
    std::size_t view_index, float spread, std::size_t neighbor_count) {
  std::vector<std::pair<float, std::size_t>> costs;
  costs.reserve(centers.size());
  for (std::size_t other_index = 0; other_index < centers.size(); ++other_index) {
    if (other_index == view_index) {
      continue;
    }
    const float cost =
        (centers[view_index] - centers[other_index]).norm() / spread +
        kDirectionWeight_ * (1.0f - directions[view_index].dot(directions[other_index]));
    costs.emplace_back(cost, other_index);
  }
  const std::size_t kept_count = std::min(neighbor_count, costs.size());
  std::partial_sort(costs.begin(), costs.begin() + static_cast<std::ptrdiff_t>(kept_count),
                    costs.end());
  std::vector<std::size_t> nearest;
  nearest.reserve(kept_count);
  for (std::size_t rank = 0; rank < kept_count; ++rank) {
    nearest.push_back(costs[rank].second);
  }
  return nearest;
}

float NeighborViewCalculator::CalculateSpread(const std::vector<Eigen::Vector3f>& centers) {
  if (centers.empty()) {
    return 0.0f;
  }
  Eigen::Vector3f middle = Eigen::Vector3f::Zero();
  for (Eigen::Index axis = 0; axis < 3; ++axis) {
    std::vector<float> values;
    values.reserve(centers.size());
    for (const auto& center : centers) {
      values.push_back(center(axis));
    }
    middle(axis) = MedianCalculator::Run(std::move(values));
  }
  std::vector<float> distances;
  distances.reserve(centers.size());
  for (const auto& center : centers) {
    distances.push_back((center - middle).norm());
  }
  return MedianCalculator::Run(std::move(distances));
}

}  // namespace phase::core::geometry

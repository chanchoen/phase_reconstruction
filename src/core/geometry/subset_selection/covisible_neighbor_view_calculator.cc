#include "core/geometry/subset_selection/covisible_neighbor_view_calculator.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/geometry/subset_selection/neighbor_view_calculator.h"

namespace phase::core::geometry {

std::vector<std::vector<std::size_t>> CovisibleNeighborViewCalculator::Run(
    const std::vector<domain::frame::PinholeCamera>& cameras, const Eigen::MatrixXf& points,
    const std::vector<std::vector<Eigen::Index>>& view_point_rows, std::size_t neighbor_count) {
  if (!HasObservations(cameras, points, view_point_rows)) {
    return NeighborViewCalculator::Run(cameras, neighbor_count);
  }
  const std::vector<std::vector<std::size_t>> fallback =
      NeighborViewCalculator::Run(cameras, kFallbackCandidateFactor_ * neighbor_count);
  const Covisibility covisibility = CalculateCovisibility(cameras, points, view_point_rows);
  std::vector<std::vector<std::size_t>> neighbors(cameras.size());
  for (std::size_t view_index = 0; view_index < cameras.size(); ++view_index) {
    neighbors[view_index] =
        SelectViews(covisibility, view_index, neighbor_count, fallback[view_index]);
  }
  return neighbors;
}

bool CovisibleNeighborViewCalculator::HasObservations(
    const std::vector<domain::frame::PinholeCamera>& cameras, const Eigen::MatrixXf& points,
    const std::vector<std::vector<Eigen::Index>>& view_point_rows) {
  return view_point_rows.size() == cameras.size() && points.cols() == 3;
}

CovisibleNeighborViewCalculator::Covisibility
CovisibleNeighborViewCalculator::CalculateCovisibility(
    const std::vector<domain::frame::PinholeCamera>& cameras, const Eigen::MatrixXf& points,
    const std::vector<std::vector<Eigen::Index>>& view_point_rows) {
  const Eigen::Index view_count = static_cast<Eigen::Index>(cameras.size());
  Covisibility covisibility;
  covisibility.shared_counts = Eigen::MatrixXi::Zero(view_count, view_count);
  covisibility.parallax_sums = Eigen::MatrixXd::Zero(view_count, view_count);
  std::vector<Eigen::Vector3f> centers;
  centers.reserve(cameras.size());
  for (const domain::frame::PinholeCamera& camera : cameras) {
    centers.push_back(camera.CenterInWorld());
  }
  const std::vector<std::vector<std::size_t>> point_views =
      CalculatePointViews(points.rows(), view_point_rows);
  std::vector<Eigen::Vector3d> rays;
  for (Eigen::Index row = 0; row < points.rows(); ++row) {
    const std::vector<std::size_t>& views = point_views[static_cast<std::size_t>(row)];
    if (views.size() > 1) {
      AccumulatePoint(points.row(row).transpose(), views, centers, &rays, &covisibility);
    }
  }
  return covisibility;
}

std::vector<std::vector<std::size_t>> CovisibleNeighborViewCalculator::CalculatePointViews(
    Eigen::Index point_count, const std::vector<std::vector<Eigen::Index>>& view_point_rows) {
  std::vector<std::vector<std::size_t>> point_views(static_cast<std::size_t>(point_count));
  for (std::size_t view_index = 0; view_index < view_point_rows.size(); ++view_index) {
    for (const Eigen::Index row : view_point_rows[view_index]) {
      if (row >= 0 && row < point_count) {
        point_views[static_cast<std::size_t>(row)].push_back(view_index);
      }
    }
  }
  return point_views;
}

void CovisibleNeighborViewCalculator::AccumulatePoint(const Eigen::Vector3f& point,
                                                      const std::vector<std::size_t>& views,
                                                      const std::vector<Eigen::Vector3f>& centers,
                                                      std::vector<Eigen::Vector3d>* rays,
                                                      Covisibility* covisibility) {
  rays->clear();
  for (const std::size_t view_index : views) {
    rays->push_back((point - centers[view_index]).cast<double>().normalized());
  }
  for (std::size_t first = 0; first < views.size(); ++first) {
    for (std::size_t second = first + 1; second < views.size(); ++second) {
      const double parallax = std::acos(std::clamp((*rays)[first].dot((*rays)[second]), -1.0, 1.0));
      const Eigen::Index first_view = static_cast<Eigen::Index>(views[first]);
      const Eigen::Index second_view = static_cast<Eigen::Index>(views[second]);
      covisibility->shared_counts(first_view, second_view) += 1;
      covisibility->shared_counts(second_view, first_view) += 1;
      covisibility->parallax_sums(first_view, second_view) += parallax;
      covisibility->parallax_sums(second_view, first_view) += parallax;
    }
  }
}

std::vector<std::size_t> CovisibleNeighborViewCalculator::SelectViews(
    const Covisibility& covisibility, std::size_t view_index, std::size_t neighbor_count,
    const std::vector<std::size_t>& fallback_views) {
  const Eigen::Index row = static_cast<Eigen::Index>(view_index);
  std::vector<std::pair<double, std::size_t>> scored;
  for (Eigen::Index other = 0; other < covisibility.shared_counts.cols(); ++other) {
    if (other != row && covisibility.shared_counts(row, other) >= kMinSharedPointCount_) {
      scored.emplace_back(covisibility.parallax_sums(row, other), static_cast<std::size_t>(other));
    }
  }
  std::stable_sort(
      scored.begin(), scored.end(),
      [](const std::pair<double, std::size_t>& left, const std::pair<double, std::size_t>& right) {
        return left.first > right.first;
      });
  std::vector<std::size_t> chosen;
  for (const std::pair<double, std::size_t>& candidate : scored) {
    if (chosen.size() == neighbor_count) {
      break;
    }
    chosen.push_back(candidate.second);
  }
  for (const std::size_t fallback_view : fallback_views) {
    if (chosen.size() == neighbor_count) {
      break;
    }
    if (std::find(chosen.begin(), chosen.end(), fallback_view) == chosen.end()) {
      chosen.push_back(fallback_view);
    }
  }
  return chosen;
}

}  // namespace phase::core::geometry

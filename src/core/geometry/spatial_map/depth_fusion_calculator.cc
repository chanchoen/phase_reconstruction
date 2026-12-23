#include "core/geometry/spatial_map/depth_fusion_calculator.h"

#include <cmath>
#include <utility>

#include "wrapped_external/tbb_include.h"

#include "core/geometry/statistics/median_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::MatrixXf> DepthFusionCalculator::Run(
    const Eigen::MatrixXf& positions, const Eigen::MatrixXf& normals,
    const Eigen::VectorXi& view_indices, const std::vector<Eigen::MatrixXf>& depths,
    const std::vector<domain::frame::PinholeCamera>& cameras,
    const std::vector<std::vector<std::size_t>>& neighbor_indices) {
  if (!IsValidInput(positions, normals, view_indices, depths, cameras, neighbor_indices)) {
    return std::nullopt;
  }
  Eigen::MatrixXf fused(positions.rows(), positions.cols());
  tbb::parallel_for(tbb::blocked_range<Eigen::Index>(0, positions.rows()),
                    [&positions, &normals, &view_indices, &depths, &cameras, &neighbor_indices,
                     &fused](const tbb::blocked_range<Eigen::Index>& range) {
                      FuseRows(positions, normals, view_indices, depths, cameras, neighbor_indices,
                               range.begin(), range.end(), &fused);
                    });
  return fused;
}

bool DepthFusionCalculator::IsValidInput(
    const Eigen::MatrixXf& positions, const Eigen::MatrixXf& normals,
    const Eigen::VectorXi& view_indices, const std::vector<Eigen::MatrixXf>& depths,
    const std::vector<domain::frame::PinholeCamera>& cameras,
    const std::vector<std::vector<std::size_t>>& neighbor_indices) {
  if (positions.cols() != 3 || normals.cols() != 3 || normals.rows() != positions.rows() ||
      view_indices.size() != positions.rows() || depths.size() != cameras.size() ||
      neighbor_indices.size() != cameras.size()) {
    return false;
  }
  return view_indices.size() == 0 ||
         (view_indices.minCoeff() >= 0 &&
          static_cast<std::size_t>(view_indices.maxCoeff()) < cameras.size());
}

void DepthFusionCalculator::FuseRows(const Eigen::MatrixXf& positions,
                                     const Eigen::MatrixXf& normals,
                                     const Eigen::VectorXi& view_indices,
                                     const std::vector<Eigen::MatrixXf>& depths,
                                     const std::vector<domain::frame::PinholeCamera>& cameras,
                                     const std::vector<std::vector<std::size_t>>& neighbor_indices,
                                     Eigen::Index row_begin, Eigen::Index row_end,
                                     Eigen::MatrixXf* fused) {
  for (Eigen::Index row = row_begin; row < row_end; ++row) {
    const Eigen::Vector3f position = positions.row(row).transpose();
    const Eigen::Vector3f normal = normals.row(row).transpose();
    const std::size_t view_index = static_cast<std::size_t>(view_indices(row));
    const float shift = CalculateNormalShift(position, normal, view_index, depths, cameras,
                                             neighbor_indices[view_index]);
    fused->row(row) = (position - shift * normal).transpose();
  }
}

float DepthFusionCalculator::CalculateNormalShift(
    const Eigen::Vector3f& position, const Eigen::Vector3f& normal, std::size_t view_index,
    const std::vector<Eigen::MatrixXf>& depths,
    const std::vector<domain::frame::PinholeCamera>& cameras,
    const std::vector<std::size_t>& neighbors) {
  std::vector<float> offsets;
  offsets.reserve(neighbors.size() + 1);
  offsets.push_back(0.0f);
  for (const std::size_t neighbor_index : neighbors) {
    if (neighbor_index >= depths.size() || neighbor_index == view_index) {
      continue;
    }
    const std::optional<float> offset =
        CalculateNormalOffset(position, normal, depths[neighbor_index], cameras[neighbor_index]);
    if (offset.has_value()) {
      offsets.push_back(*offset);
    }
  }
  return MedianCalculator::Run(std::move(offsets));
}

std::optional<float> DepthFusionCalculator::CalculateNormalOffset(
    const Eigen::Vector3f& position, const Eigen::Vector3f& normal, const Eigen::MatrixXf& depth,
    const domain::frame::PinholeCamera& camera) {
  const Eigen::Vector3f seen =
      camera.rotation_camera_from_world() * position + camera.translation_camera_from_world();
  if (!(seen.z() > 0.0f)) {
    return std::nullopt;
  }
  const float x = camera.fx() * seen.x() / seen.z() + camera.cx();
  const float y = camera.fy() * seen.y() / seen.z() + camera.cy();
  if (!(x >= 0.0f && x < static_cast<float>(depth.cols()) && y >= 0.0f &&
        y < static_cast<float>(depth.rows()))) {
    return std::nullopt;
  }
  const float surface_depth = depth(static_cast<Eigen::Index>(y), static_cast<Eigen::Index>(x));
  if (!(surface_depth > 0.0f) ||
      !(std::abs(surface_depth / seen.z() - 1.0f) < kMaxRelativeDifference_)) {
    return std::nullopt;
  }
  const Eigen::Vector3f ray = camera.rotation_camera_from_world().transpose() * (seen / seen.z());
  const float along_normal = ray.dot(normal);
  if (!(std::abs(along_normal) > kMinIncidenceCosine_ * ray.norm())) {
    return std::nullopt;
  }
  return (seen.z() - surface_depth) * along_normal;
}

}  // namespace phase::core::geometry

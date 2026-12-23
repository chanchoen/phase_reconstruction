#include "core/geometry/spatial_map/depth_consistency_calculator.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "core/geometry/projection/camera_pixel_back_projector.h"

namespace phase::core::geometry {

const Eigen::MatrixXi& DepthAgreement::agreement_counts() const {
  return agreement_counts_;
}

Eigen::MatrixXi& DepthAgreement::agreement_counts() {
  return agreement_counts_;
}

void DepthAgreement::set_agreement_counts(const Eigen::MatrixXi& agreement_counts) {
  agreement_counts_ = agreement_counts;
}

const Eigen::MatrixXi& DepthAgreement::conflict_counts() const {
  return conflict_counts_;
}

Eigen::MatrixXi& DepthAgreement::conflict_counts() {
  return conflict_counts_;
}

void DepthAgreement::set_conflict_counts(const Eigen::MatrixXi& conflict_counts) {
  conflict_counts_ = conflict_counts;
}

const Eigen::MatrixXi& DepthAgreement::occlusion_counts() const {
  return occlusion_counts_;
}

Eigen::MatrixXi& DepthAgreement::occlusion_counts() {
  return occlusion_counts_;
}

void DepthAgreement::set_occlusion_counts(const Eigen::MatrixXi& occlusion_counts) {
  occlusion_counts_ = occlusion_counts;
}

std::optional<DepthAgreement> DepthConsistencyCalculator::Run(
    const std::vector<Eigen::MatrixXf>& depths,
    const std::vector<domain::frame::PinholeCamera>& cameras, std::size_t view_index,
    const std::vector<std::size_t>& neighbor_indices) {
  if (!IsValidInput(depths, cameras, view_index)) {
    return std::nullopt;
  }
  const Eigen::MatrixXf& depth = depths[view_index];
  DepthAgreement agreement;
  agreement.agreement_counts() = Eigen::MatrixXi::Zero(depth.rows(), depth.cols());
  agreement.conflict_counts() = Eigen::MatrixXi::Zero(depth.rows(), depth.cols());
  agreement.occlusion_counts() = Eigen::MatrixXi::Zero(depth.rows(), depth.cols());
  for (const std::size_t neighbor_index : neighbor_indices) {
    if (neighbor_index >= depths.size() || neighbor_index == view_index ||
        !IsUsable(depths[neighbor_index], cameras[neighbor_index])) {
      continue;
    }
    AccumulateAgreement(depth, cameras[view_index], depths[neighbor_index], cameras[neighbor_index],
                        &agreement);
    AccumulateOcclusion(depth, cameras[view_index], depths[neighbor_index], cameras[neighbor_index],
                        &agreement);
  }
  return agreement;
}

bool DepthConsistencyCalculator::IsValidInput(
    const std::vector<Eigen::MatrixXf>& depths,
    const std::vector<domain::frame::PinholeCamera>& cameras, std::size_t view_index) {
  return depths.size() == cameras.size() && view_index < depths.size() &&
         IsUsable(depths[view_index], cameras[view_index]);
}

bool DepthConsistencyCalculator::IsUsable(const Eigen::MatrixXf& depth,
                                          const domain::frame::PinholeCamera& camera) {
  return depth.size() > 0 && camera.width() == depth.cols() && camera.height() == depth.rows();
}

void DepthConsistencyCalculator::AccumulateAgreement(
    const Eigen::MatrixXf& depth, const domain::frame::PinholeCamera& camera,
    const Eigen::MatrixXf& other_depth, const domain::frame::PinholeCamera& other_camera,
    DepthAgreement* agreement) {
  const Eigen::Matrix3f other_from_camera =
      other_camera.rotation_camera_from_world() * camera.rotation_camera_from_world().transpose();
  const Eigen::Vector3f other_offset = other_camera.translation_camera_from_world() -
                                       other_from_camera * camera.translation_camera_from_world();
  const float other_width = static_cast<float>(other_depth.cols());
  const float other_height = static_cast<float>(other_depth.rows());
  Eigen::MatrixXi& agreement_counts = agreement->agreement_counts();
  Eigen::MatrixXi& conflict_counts = agreement->conflict_counts();
  for (Eigen::Index column = 0; column < depth.cols(); ++column) {
    for (Eigen::Index row = 0; row < depth.rows(); ++row) {
      const float z = depth(row, column);
      if (!(z > 0.0f)) {
        continue;
      }
      const Eigen::Vector3f seen =
          other_from_camera * CameraPixelBackProjector::Run(camera, column, row, z) + other_offset;
      if (!(seen.z() > 0.0f)) {
        continue;
      }
      const float x = other_camera.fx() * seen.x() / seen.z() + other_camera.cx();
      const float y = other_camera.fy() * seen.y() / seen.z() + other_camera.cy();
      if (!(x >= 0.0f && x < other_width && y >= 0.0f && y < other_height)) {
        continue;
      }
      const float other_estimate =
          other_depth(static_cast<Eigen::Index>(y), static_cast<Eigen::Index>(x));
      if (!(other_estimate > 0.0f)) {
        continue;
      }
      const float tolerance = kRelativeTolerance_ * seen.z();
      if (std::abs(other_estimate - seen.z()) < tolerance) {
        agreement_counts(row, column) += 1;
      } else if (other_estimate > seen.z() + tolerance) {
        conflict_counts(row, column) += 1;
      }
    }
  }
}

void DepthConsistencyCalculator::AccumulateOcclusion(
    const Eigen::MatrixXf& depth, const domain::frame::PinholeCamera& camera,
    const Eigen::MatrixXf& other_depth, const domain::frame::PinholeCamera& other_camera,
    DepthAgreement* agreement) {
  const Eigen::MatrixXf nearest = CalculateNearestDepths(depth, camera, other_depth, other_camera);
  Eigen::MatrixXi& occlusion_counts = agreement->occlusion_counts();
  for (Eigen::Index pixel = 0; pixel < depth.size(); ++pixel) {
    const float z = depth.data()[pixel];
    if (z > 0.0f && nearest.data()[pixel] < z - kRelativeTolerance_ * z) {
      occlusion_counts.data()[pixel] += 1;
    }
  }
}

Eigen::MatrixXf DepthConsistencyCalculator::CalculateNearestDepths(
    const Eigen::MatrixXf& depth, const domain::frame::PinholeCamera& camera,
    const Eigen::MatrixXf& other_depth, const domain::frame::PinholeCamera& other_camera) {
  const Eigen::Matrix3f camera_from_other =
      camera.rotation_camera_from_world() * other_camera.rotation_camera_from_world().transpose();
  const Eigen::Vector3f offset = camera.translation_camera_from_world() -
                                 camera_from_other * other_camera.translation_camera_from_world();
  const float width = static_cast<float>(depth.cols());
  const float height = static_cast<float>(depth.rows());
  Eigen::MatrixXf nearest =
      Eigen::MatrixXf::Constant(depth.rows(), depth.cols(), std::numeric_limits<float>::infinity());
  for (Eigen::Index column = 0; column < other_depth.cols(); ++column) {
    for (Eigen::Index row = 0; row < other_depth.rows(); ++row) {
      const float z = other_depth(row, column);
      if (!(z > 0.0f)) {
        continue;
      }
      const Eigen::Vector3f seen =
          camera_from_other * CameraPixelBackProjector::Run(other_camera, column, row, z) + offset;
      if (!(seen.z() > 0.0f)) {
        continue;
      }
      const float x = camera.fx() * seen.x() / seen.z() + camera.cx();
      const float y = camera.fy() * seen.y() / seen.z() + camera.cy();
      if (!(x >= 0.0f && x < width && y >= 0.0f && y < height)) {
        continue;
      }
      float& nearest_depth = nearest(static_cast<Eigen::Index>(y), static_cast<Eigen::Index>(x));
      nearest_depth = std::min(nearest_depth, seen.z());
    }
  }
  return nearest;
}

}  // namespace phase::core::geometry

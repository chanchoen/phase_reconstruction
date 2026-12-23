#include "core/geometry/structure_from_motion/normalized_keypoint_calculator.h"

#include <vector>

#include "core/geometry/image/lens_undistortion_calculator_with_newton.h"
#include "core/geometry/image/sparse_camera_distortion_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::Matrix<double, Eigen::Dynamic, 2>> NormalizedKeypointCalculator::Run(
    const domain::frame::SparseCamera& camera,
    const Eigen::Matrix<float, Eigen::Dynamic, 2>& keypoints) {
  const std::optional<Intrinsics> intrinsics = CalculateIntrinsics(camera);
  if (!intrinsics) {
    return std::nullopt;
  }
  Eigen::Matrix<double, Eigen::Dynamic, 2> normalized(keypoints.rows(), 2);
  for (Eigen::Index row = 0; row < keypoints.rows(); ++row) {
    const Eigen::Vector2d distorted(
        (static_cast<double>(keypoints(row, 0)) - intrinsics->center_x) / intrinsics->focal_x,
        (static_cast<double>(keypoints(row, 1)) - intrinsics->center_y) / intrinsics->focal_y);
    const std::optional<Eigen::Vector2d> undistorted =
        LensUndistortionCalculatorWithNewton::Run(intrinsics->distortion, distorted);
    normalized.row(row) = undistorted.value_or(distorted).transpose();
  }
  return normalized;
}

std::optional<NormalizedKeypointCalculator::Intrinsics>
NormalizedKeypointCalculator::CalculateIntrinsics(const domain::frame::SparseCamera& camera) {
  const std::size_t focal_count = camera.FocalCount();
  const std::vector<double>& params = camera.params();
  if (!camera.IsPinholeFamily() ||
      params.size() < focal_count + domain::frame::SparseCamera::kPrincipalPointValueCount_ +
                          camera.DistortionCoefficientCount()) {
    return std::nullopt;
  }
  Intrinsics intrinsics;
  intrinsics.focal_x = params[0];
  intrinsics.focal_y = params[focal_count - 1];
  intrinsics.center_x = params[focal_count];
  intrinsics.center_y = params[focal_count + 1];
  if (!(intrinsics.focal_x > 0.0) || !(intrinsics.focal_y > 0.0)) {
    return std::nullopt;
  }
  intrinsics.distortion = SparseCameraDistortionCalculator::Run(camera);
  return intrinsics;
}

}  // namespace phase::core::geometry

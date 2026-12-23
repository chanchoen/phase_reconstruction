#include "core/geometry/registration/camera_up_rotation_calculator.h"

#include <algorithm>
#include <cmath>

#include "core/geometry/registration/camera_mean_up_calculator.h"

namespace phase::core::geometry {

const Eigen::Matrix3d& CameraUpRotation::aligned_from_solved() const {
  return aligned_from_solved_;
}

Eigen::Matrix3d& CameraUpRotation::aligned_from_solved() {
  return aligned_from_solved_;
}

void CameraUpRotation::set_aligned_from_solved(const Eigen::Matrix3d& aligned_from_solved) {
  aligned_from_solved_ = aligned_from_solved;
}

double CameraUpRotation::angle_degrees() const {
  return angle_degrees_;
}

void CameraUpRotation::set_angle_degrees(double angle_degrees) {
  angle_degrees_ = angle_degrees;
}

std::optional<CameraUpRotation> CameraUpRotationCalculator::Run(
    const std::vector<Eigen::Matrix3d>& rotations_camera_from_world) {
  const std::optional<Eigen::Vector3d> up = Up(rotations_camera_from_world);
  if (!up.has_value()) {
    return std::nullopt;
  }
  const double cosine = std::clamp(up->dot(Eigen::Vector3d::UnitZ()), -1.0, 1.0);
  const double angle_degrees = std::acos(cosine) * 180.0 / kHalfTurnRadians_;
  if (angle_degrees < kToleranceDegrees_) {
    return std::nullopt;
  }
  CameraUpRotation rotation;
  rotation.set_aligned_from_solved(RotationOnto(*up, Eigen::Vector3d::UnitZ()));
  rotation.set_angle_degrees(angle_degrees);
  return rotation;
}

std::optional<Eigen::Vector3d> CameraUpRotationCalculator::Up(
    const std::vector<Eigen::Matrix3d>& rotations_camera_from_world) {
  const std::vector<Eigen::Matrix3d> rotations_world_from_camera =
      FiniteWorldFromCamera(rotations_camera_from_world);
  Eigen::Vector3d mean_up = CameraMeanUpCalculator::CalculateSum(rotations_world_from_camera);
  if (rotations_world_from_camera.empty() || mean_up.norm() <= kMinUpNorm_) {
    return std::nullopt;
  }
  mean_up.normalize();
  const Eigen::SelfAdjointEigenSolver<Eigen::Matrix3d> solver(
      RightScatter(rotations_world_from_camera));
  if (solver.info() != Eigen::Success) {
    return std::nullopt;
  }
  Eigen::Vector3d up;
  if (IsSingleRightDirection(solver.eigenvalues())) {
    const Eigen::Vector3d right = solver.eigenvectors().col(2);
    up = mean_up - mean_up.dot(right) * right;
    if (up.norm() <= kMinUpNorm_) {
      return std::nullopt;
    }
    up.normalize();
  } else {
    up = solver.eigenvectors().col(0).normalized();
    if (up.dot(mean_up) < 0.0) {
      up = -up;
    }
  }
  return up;
}

std::vector<Eigen::Matrix3d> CameraUpRotationCalculator::FiniteWorldFromCamera(
    const std::vector<Eigen::Matrix3d>& rotations_camera_from_world) {
  std::vector<Eigen::Matrix3d> rotations_world_from_camera;
  rotations_world_from_camera.reserve(rotations_camera_from_world.size());
  for (const Eigen::Matrix3d& rotation : rotations_camera_from_world) {
    if (rotation.allFinite()) {
      rotations_world_from_camera.push_back(rotation.transpose());
    }
  }
  return rotations_world_from_camera;
}

Eigen::Matrix3d CameraUpRotationCalculator::RightScatter(
    const std::vector<Eigen::Matrix3d>& rotations_world_from_camera) {
  Eigen::Matrix3d scatter = Eigen::Matrix3d::Zero();
  for (const Eigen::Matrix3d& world_from_camera : rotations_world_from_camera) {
    const Eigen::Vector3d right = world_from_camera.col(0);
    scatter += right * right.transpose();
  }
  return scatter;
}

bool CameraUpRotationCalculator::IsSingleRightDirection(
    const Eigen::Vector3d& ascending_eigenvalues) {
  return ascending_eigenvalues(1) <= kDegenerateRatio_ * ascending_eigenvalues(2);
}

Eigen::Matrix3d CameraUpRotationCalculator::RotationOnto(const Eigen::Vector3d& from,
                                                         const Eigen::Vector3d& to) {
  const Eigen::Vector3d axis = from.cross(to);
  const double sine = axis.norm();
  const double cosine = from.dot(to);
  if (sine <= kMinSine_) {
    if (cosine > 0.0) {
      return Eigen::Matrix3d::Identity();
    }
    return HalfTurnAcross(from);
  }
  return Eigen::AngleAxisd(std::atan2(sine, cosine), axis / sine).toRotationMatrix();
}

Eigen::Matrix3d CameraUpRotationCalculator::HalfTurnAcross(const Eigen::Vector3d& from) {
  const Eigen::Vector3d across = std::abs(from.x()) < kMaxAxisAlignment_
                                     ? from.cross(Eigen::Vector3d::UnitX())
                                     : from.cross(Eigen::Vector3d::UnitY());
  return Eigen::AngleAxisd(kHalfTurnRadians_, across.normalized()).toRotationMatrix();
}

}  // namespace phase::core::geometry

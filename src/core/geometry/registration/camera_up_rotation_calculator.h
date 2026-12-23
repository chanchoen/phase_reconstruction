#ifndef CORE_GEOMETRY_REGISTRATION_CAMERA_UP_ROTATION_CALCULATOR_H_
#define CORE_GEOMETRY_REGISTRATION_CAMERA_UP_ROTATION_CALCULATOR_H_

#include <optional>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class CameraUpRotation {
 public:
  const Eigen::Matrix3d& aligned_from_solved() const;
  Eigen::Matrix3d& aligned_from_solved();
  void set_aligned_from_solved(const Eigen::Matrix3d& aligned_from_solved);
  double angle_degrees() const;
  void set_angle_degrees(double angle_degrees);

 private:
  Eigen::Matrix3d aligned_from_solved_ = Eigen::Matrix3d::Identity();
  double angle_degrees_ = 0.0;
};

class CameraUpRotationCalculator {
 public:
  static constexpr double kToleranceDegrees_ = 1.0;

  static std::optional<CameraUpRotation> Run(
      const std::vector<Eigen::Matrix3d>& rotations_camera_from_world);

 private:
  static constexpr double kMaxAxisAlignment_ = 0.9;
  static constexpr double kMinSine_ = 1e-12;
  static constexpr double kMinUpNorm_ = 1e-9;
  static constexpr double kDegenerateRatio_ = 0.05;
  static constexpr double kHalfTurnRadians_ = 3.14159265358979323846;

  static std::optional<Eigen::Vector3d> Up(
      const std::vector<Eigen::Matrix3d>& rotations_camera_from_world);
  static std::vector<Eigen::Matrix3d> FiniteWorldFromCamera(
      const std::vector<Eigen::Matrix3d>& rotations_camera_from_world);
  static Eigen::Matrix3d RightScatter(
      const std::vector<Eigen::Matrix3d>& rotations_world_from_camera);
  static bool IsSingleRightDirection(const Eigen::Vector3d& ascending_eigenvalues);
  static Eigen::Matrix3d HalfTurnAcross(const Eigen::Vector3d& from);
  static Eigen::Matrix3d RotationOnto(const Eigen::Vector3d& from, const Eigen::Vector3d& to);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_REGISTRATION_CAMERA_UP_ROTATION_CALCULATOR_H_

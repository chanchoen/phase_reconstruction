#ifndef CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_ROTATION_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_ROTATION_CALCULATOR_H_

#include <numbers>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class SphericalHarmonicsRotationCalculator {
 public:
  static Eigen::MatrixXf Run(const Eigen::MatrixXf& coefficients, int degree,
                             const Eigen::Matrix3f& rotation);

 private:
  static constexpr int kChannelCount_ = 3;
  static constexpr int kDirectionCount_ = 32;
  static constexpr double kGoldenAngle_ =
      2.0 * std::numbers::pi / (std::numbers::phi * std::numbers::phi);

  static bool IsValidInput(const Eigen::MatrixXf& coefficients, int degree);
  static Eigen::Matrix3Xf CalculateDirections();
  static Eigen::MatrixXd CalculateBasisMatrix(const Eigen::Matrix3Xf& directions, int degree);
  static Eigen::MatrixXf CalculateBandRotation(const Eigen::MatrixXd& basis,
                                               const Eigen::MatrixXd& turned_basis, int band);
  static void RotateBand(const Eigen::MatrixXf& band_rotation, int band,
                         Eigen::MatrixXf* coefficients);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_ROTATION_CALCULATOR_H_

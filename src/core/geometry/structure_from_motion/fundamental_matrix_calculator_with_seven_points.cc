#include "core/geometry/structure_from_motion/fundamental_matrix_calculator_with_seven_points.h"

#include <cmath>
#include <complex>

#include "core/geometry/structure_from_motion/epipolar_constraint_calculator.h"
#include "core/geometry/structure_from_motion/image_point_normalization_calculator.h"

namespace phase::core::geometry {

std::vector<Eigen::Matrix3d> FundamentalMatrixCalculatorWithSevenPoints::Run(
    const Points& first_points, const Points& second_points) {
  const NormalizedImagePoints first = ImagePointNormalizationCalculator::Run(first_points);
  const NormalizedImagePoints second = ImagePointNormalizationCalculator::Run(second_points);
  const Constraints constraints = CalculateConstraints(first.points(), second.points());
  const Eigen::HouseholderQR<
      Eigen::Matrix<double, NormalMatrixNullVectorCalculator::kValueCount_, kPointCount_>>
      decomposition(constraints.transpose());
  const NormalMatrixNullVectorCalculator::NormalMatrix basis = decomposition.householderQ();
  const Eigen::Matrix3d first_basis =
      NormalMatrixNullVectorCalculator::MatrixOfValues(basis.col(kPointCount_).data());
  const Eigen::Matrix3d second_basis =
      NormalMatrixNullVectorCalculator::MatrixOfValues(basis.col(kPointCount_ + 1).data());
  std::vector<Eigen::Matrix3d> solutions;
  for (const double mixture : SolveSingularMixtures(first_basis, second_basis)) {
    const Eigen::Matrix3d normalized = first_basis + mixture * second_basis;
    const Eigen::Matrix3d fundamental =
        second.normalized_from_image().transpose() * normalized * first.normalized_from_image();
    const double norm = fundamental.norm();
    if (norm > 0.0 && std::isfinite(norm)) {
      solutions.push_back(fundamental / norm);
    }
  }
  return solutions;
}

FundamentalMatrixCalculatorWithSevenPoints::Constraints
FundamentalMatrixCalculatorWithSevenPoints::CalculateConstraints(
    const Eigen::Matrix<double, Eigen::Dynamic, 2>& first,
    const Eigen::Matrix<double, Eigen::Dynamic, 2>& second) {
  Constraints constraints;
  for (Eigen::Index point = 0; point < kPointCount_; ++point) {
    constraints.row(point) = EpipolarConstraintCalculator::Run(first.row(point).transpose(),
                                                               second.row(point).transpose())
                                 .transpose();
  }
  return constraints;
}

std::vector<double> FundamentalMatrixCalculatorWithSevenPoints::SolveSingularMixtures(
    const Eigen::Matrix3d& first_basis, const Eigen::Matrix3d& second_basis) {
  const double at_zero = first_basis.determinant();
  const double at_one = (first_basis + second_basis).determinant();
  const double at_minus_one = (first_basis - second_basis).determinant();
  const double cubic = second_basis.determinant();
  const double quadratic = 0.5 * (at_one + at_minus_one) - at_zero;
  const double linear = 0.5 * (at_one - at_minus_one) - cubic;
  return SolveCubic(Eigen::Vector4d(at_zero, linear, quadratic, cubic));
}

std::vector<double> FundamentalMatrixCalculatorWithSevenPoints::SolveCubic(
    const Eigen::Vector4d& coefficients) {
  std::vector<double> roots;
  const double scale = coefficients.cwiseAbs().maxCoeff();
  if (!(scale > 0.0)) {
    return roots;
  }
  if (std::abs(coefficients(3)) < kMinLeadingCoefficient_ * scale) {
    const double discriminant =
        coefficients(1) * coefficients(1) - 4.0 * coefficients(2) * coefficients(0);
    if (std::abs(coefficients(2)) < kMinLeadingCoefficient_ * scale) {
      if (std::abs(coefficients(1)) > kMinLeadingCoefficient_ * scale) {
        roots.push_back(-coefficients(0) / coefficients(1));
      }
    } else if (discriminant >= 0.0) {
      roots.push_back((-coefficients(1) + std::sqrt(discriminant)) / (2.0 * coefficients(2)));
      roots.push_back((-coefficients(1) - std::sqrt(discriminant)) / (2.0 * coefficients(2)));
    }
    return roots;
  }
  Eigen::Matrix3d companion = Eigen::Matrix3d::Zero();
  companion(1, 0) = 1.0;
  companion(2, 1) = 1.0;
  companion(0, 2) = -coefficients(0) / coefficients(3);
  companion(1, 2) = -coefficients(1) / coefficients(3);
  companion(2, 2) = -coefficients(2) / coefficients(3);
  const Eigen::EigenSolver<Eigen::Matrix3d> solver(companion, false);
  for (Eigen::Index root = 0; root < 3; ++root) {
    const std::complex<double> value = solver.eigenvalues()(root);
    if (std::abs(value.imag()) <= kMaxImaginaryPart_ * (1.0 + std::abs(value.real()))) {
      roots.push_back(value.real());
    }
  }
  return roots;
}

}  // namespace phase::core::geometry

#include "core/geometry/splatting/spherical_harmonics_rotation_calculator.h"

#include <cmath>
#include <cstddef>

#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"

namespace phase::core::geometry {

Eigen::MatrixXf SphericalHarmonicsRotationCalculator::Run(const Eigen::MatrixXf& coefficients,
                                                          int degree,
                                                          const Eigen::Matrix3f& rotation) {
  if (!IsValidInput(coefficients, degree) || degree == 0 || coefficients.rows() == 0) {
    return coefficients;
  }
  const Eigen::Matrix3Xf directions = CalculateDirections();
  const Eigen::Matrix3Xf turned_directions = rotation.transpose() * directions;
  const Eigen::MatrixXd basis = CalculateBasisMatrix(directions, degree);
  const Eigen::MatrixXd turned_basis = CalculateBasisMatrix(turned_directions, degree);
  Eigen::MatrixXf rotated = coefficients;
  for (int band = 1; band <= degree; ++band) {
    RotateBand(CalculateBandRotation(basis, turned_basis, band), band, &rotated);
  }
  return rotated;
}

bool SphericalHarmonicsRotationCalculator::IsValidInput(const Eigen::MatrixXf& coefficients,
                                                        int degree) {
  if (degree < 0 || degree > SphericalHarmonicsBasisCalculator::kMaximumDegree_) {
    return false;
  }
  const Eigen::Index basis_count = static_cast<Eigen::Index>((degree + 1) * (degree + 1));
  return coefficients.cols() >= kChannelCount_ * basis_count;
}

Eigen::Matrix3Xf SphericalHarmonicsRotationCalculator::CalculateDirections() {
  Eigen::Matrix3Xf directions(3, kDirectionCount_);
  for (int direction_index = 0; direction_index < kDirectionCount_; ++direction_index) {
    const double z = 1.0 - (2.0 * direction_index + 1.0) / kDirectionCount_;
    const double radius = std::sqrt(1.0 - z * z);
    const double angle = kGoldenAngle_ * direction_index;
    directions.col(direction_index) =
        Eigen::Vector3d(radius * std::cos(angle), radius * std::sin(angle), z).cast<float>();
  }
  return directions;
}

Eigen::MatrixXd SphericalHarmonicsRotationCalculator::CalculateBasisMatrix(
    const Eigen::Matrix3Xf& directions, int degree) {
  const Eigen::Index basis_count = static_cast<Eigen::Index>((degree + 1) * (degree + 1));
  Eigen::MatrixXd basis(directions.cols(), basis_count);
  for (Eigen::Index direction_index = 0; direction_index < directions.cols(); ++direction_index) {
    const SphericalHarmonicsBasisCalculator::BasisValues values =
        SphericalHarmonicsBasisCalculator::Run(directions.col(direction_index), degree);
    for (Eigen::Index basis_index = 0; basis_index < basis_count; ++basis_index) {
      basis(direction_index, basis_index) =
          static_cast<double>(values[static_cast<std::size_t>(basis_index)]);
    }
  }
  return basis;
}

Eigen::MatrixXf SphericalHarmonicsRotationCalculator::CalculateBandRotation(
    const Eigen::MatrixXd& basis, const Eigen::MatrixXd& turned_basis, int band) {
  const Eigen::Index first_basis = static_cast<Eigen::Index>(band * band);
  const Eigen::Index width = static_cast<Eigen::Index>(2 * band + 1);
  const Eigen::MatrixXd band_basis = basis.middleCols(first_basis, width);
  const Eigen::MatrixXd turned_band_basis = turned_basis.middleCols(first_basis, width);
  const Eigen::MatrixXd band_rotation = band_basis.colPivHouseholderQr().solve(turned_band_basis);
  return band_rotation.cast<float>();
}

void SphericalHarmonicsRotationCalculator::RotateBand(const Eigen::MatrixXf& band_rotation,
                                                      int band, Eigen::MatrixXf* coefficients) {
  const Eigen::Index width = static_cast<Eigen::Index>(2 * band + 1);
  for (int channel = 0; channel < kChannelCount_; ++channel) {
    const Eigen::Index first_column =
        static_cast<Eigen::Index>(kChannelCount_ * band * band + channel);
    const Eigen::MatrixXf band_coefficients =
        (*coefficients)(Eigen::all, Eigen::seqN(first_column, width, kChannelCount_));
    (*coefficients)(Eigen::all, Eigen::seqN(first_column, width, kChannelCount_)) =
        band_coefficients * band_rotation.transpose();
  }
}

}  // namespace phase::core::geometry

#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"

#include <stdexcept>

namespace phase::core::geometry {

SphericalHarmonicsBasisCalculator::BasisValues SphericalHarmonicsBasisCalculator::Run(
    const Eigen::Vector3f& direction, int degree, BasisDirectionGradients* direction_gradients) {
  if (degree < 0 || degree > kMaximumDegree_) {
    throw std::invalid_argument("Spherical harmonics degree must be between 0 and 3.");
  }
  if (direction_gradients != nullptr) {
    CalculateDirectionGradients(direction, degree, direction_gradients);
  }

  BasisValues basis{};
  basis[0] = kBasisNormalization_[0];
  if (degree < 1) {
    return basis;
  }
  const float x = direction.x();
  const float y = direction.y();
  const float z = direction.z();
  basis[1] = kBasisNormalization_[1] * y;
  basis[2] = kBasisNormalization_[2] * z;
  basis[3] = kBasisNormalization_[3] * x;
  if (degree < 2) {
    return basis;
  }
  const float xx = x * x;
  const float yy = y * y;
  const float zz = z * z;
  basis[4] = kBasisNormalization_[4] * x * y;
  basis[5] = kBasisNormalization_[5] * y * z;
  basis[6] = kBasisNormalization_[6] * (2.0f * zz - xx - yy);
  basis[7] = kBasisNormalization_[7] * x * z;
  basis[8] = kBasisNormalization_[8] * (xx - yy);
  if (degree < 3) {
    return basis;
  }
  basis[9] = kBasisNormalization_[9] * y * (3.0f * xx - yy);
  basis[10] = kBasisNormalization_[10] * x * y * z;
  basis[11] = kBasisNormalization_[11] * y * (4.0f * zz - xx - yy);
  basis[12] = kBasisNormalization_[12] * z * (2.0f * zz - 3.0f * xx - 3.0f * yy);
  basis[13] = kBasisNormalization_[13] * x * (4.0f * zz - xx - yy);
  basis[14] = kBasisNormalization_[14] * z * (xx - yy);
  basis[15] = kBasisNormalization_[15] * x * (xx - 3.0f * yy);
  return basis;
}

void SphericalHarmonicsBasisCalculator::CalculateDirectionGradients(
    const Eigen::Vector3f& direction, int degree, BasisDirectionGradients* direction_gradients) {
  BasisDirectionGradients& gradient = *direction_gradients;
  gradient.fill(Eigen::Vector3f::Zero());
  if (degree < 1) {
    return;
  }
  const float x = direction.x();
  const float y = direction.y();
  const float z = direction.z();
  gradient[1] = Eigen::Vector3f(0.0f, kBasisNormalization_[1], 0.0f);
  gradient[2] = Eigen::Vector3f(0.0f, 0.0f, kBasisNormalization_[2]);
  gradient[3] = Eigen::Vector3f(kBasisNormalization_[3], 0.0f, 0.0f);
  if (degree < 2) {
    return;
  }
  const float xx = x * x;
  const float yy = y * y;
  const float zz = z * z;
  gradient[4] = kBasisNormalization_[4] * Eigen::Vector3f(y, x, 0.0f);
  gradient[5] = kBasisNormalization_[5] * Eigen::Vector3f(0.0f, z, y);
  gradient[6] = kBasisNormalization_[6] * Eigen::Vector3f(-2.0f * x, -2.0f * y, 4.0f * z);
  gradient[7] = kBasisNormalization_[7] * Eigen::Vector3f(z, 0.0f, x);
  gradient[8] = kBasisNormalization_[8] * Eigen::Vector3f(2.0f * x, -2.0f * y, 0.0f);
  if (degree < 3) {
    return;
  }
  gradient[9] =
      kBasisNormalization_[9] * Eigen::Vector3f(6.0f * x * y, 3.0f * xx - 3.0f * yy, 0.0f);
  gradient[10] = kBasisNormalization_[10] * Eigen::Vector3f(y * z, x * z, x * y);
  gradient[11] = kBasisNormalization_[11] *
                 Eigen::Vector3f(-2.0f * x * y, 4.0f * zz - xx - 3.0f * yy, 8.0f * y * z);
  gradient[12] = kBasisNormalization_[12] *
                 Eigen::Vector3f(-6.0f * x * z, -6.0f * y * z, 6.0f * zz - 3.0f * xx - 3.0f * yy);
  gradient[13] = kBasisNormalization_[13] *
                 Eigen::Vector3f(4.0f * zz - 3.0f * xx - yy, -2.0f * x * y, 8.0f * x * z);
  gradient[14] = kBasisNormalization_[14] * Eigen::Vector3f(2.0f * x * z, -2.0f * y * z, xx - yy);
  gradient[15] =
      kBasisNormalization_[15] * Eigen::Vector3f(3.0f * xx - 3.0f * yy, -6.0f * x * y, 0.0f);
}

}  // namespace phase::core::geometry

#include "core/geometry/splatting/gaussian_tint_calculator.h"

#include <algorithm>

#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"

namespace phase::core::geometry {

domain::splat::GaussianSet GaussianTintCalculator::Run(const domain::splat::GaussianSet& gaussians,
                                                       const Eigen::Vector3f& tint) {
  domain::splat::GaussianSet tinted = gaussians;
  Eigen::MatrixXf& coefficients = tinted.sh_coefficients();
  if (coefficients.cols() < kChannelCount_) {
    return tinted;
  }
  const float basis = static_cast<float>(SphericalHarmonicsBasisCalculator::kDegreeZeroBasis_);
  for (Eigen::Index row = 0; row < coefficients.rows(); ++row) {
    const Eigen::Vector3f dc = coefficients.row(row).head<kChannelCount_>().transpose();
    const Eigen::Vector3f color = Eigen::Vector3f::Constant(kColorOffset_) + basis * dc;
    const float shade = kShadeFloor_ + (1.0f - kShadeFloor_) * CalculateLuma(color);
    const Eigen::Vector3f painted = shade * tint;
    coefficients.row(row).setZero();
    coefficients.row(row).head<kChannelCount_>() =
        ((painted - Eigen::Vector3f::Constant(kColorOffset_)) / basis).transpose();
  }
  return tinted;
}

float GaussianTintCalculator::CalculateLuma(const Eigen::Vector3f& color) {
  const float luma = kRedLuma_ * color.x() + kGreenLuma_ * color.y() + kBlueLuma_ * color.z();
  return std::clamp(luma, 0.0f, 1.0f);
}

}  // namespace phase::core::geometry

#include "core/geometry/splatting/spherical_harmonics_evaluator.h"

#include <stdexcept>

#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"

namespace phase::core::geometry {

Eigen::Vector3f SphericalHarmonicsEvaluator::Run(const CoefficientRow& coefficients, int degree,
                                                 const Eigen::Vector3f& view_direction_world) {
  if (degree < 0 || degree > SphericalHarmonicsBasisCalculator::kMaximumDegree_) {
    throw std::invalid_argument("Spherical harmonics degree must be between 0 and 3.");
  }
  const int basis_count = (degree + 1) * (degree + 1);
  if (coefficients.size() < static_cast<Eigen::Index>(kChannelCount_ * basis_count)) {
    throw std::invalid_argument(
        "Spherical harmonics coefficient row is too short for the requested degree.");
  }

  const float direction_norm = view_direction_world.norm();
  const Eigen::Vector3f direction = direction_norm > 0.0f
                                        ? Eigen::Vector3f(view_direction_world / direction_norm)
                                        : Eigen::Vector3f::Zero();
  const SphericalHarmonicsBasisCalculator::BasisValues basis =
      SphericalHarmonicsBasisCalculator::Run(direction, degree);

  Eigen::Vector3f color = Eigen::Vector3f::Constant(kColorOffset_);
  for (int basis_index = 0; basis_index < basis_count; ++basis_index) {
    for (int channel = 0; channel < kChannelCount_; ++channel) {
      color(channel) += basis[basis_index] * coefficients(kChannelCount_ * basis_index + channel);
    }
  }
  return color.cwiseMax(0.0f);
}

}  // namespace phase::core::geometry

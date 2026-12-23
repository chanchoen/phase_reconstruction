#include "core/geometry/splatting/spherical_harmonics_gradient_calculator.h"

#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"

namespace phase::core::geometry {

const Eigen::RowVectorXf& SphericalHarmonicsGradient::coefficients() const {
  return coefficients_;
}

Eigen::RowVectorXf& SphericalHarmonicsGradient::coefficients() {
  return coefficients_;
}

void SphericalHarmonicsGradient::set_coefficients(const Eigen::RowVectorXf& coefficients) {
  coefficients_ = coefficients;
}

const Eigen::Vector3f& SphericalHarmonicsGradient::view_direction() const {
  return view_direction_;
}

Eigen::Vector3f& SphericalHarmonicsGradient::view_direction() {
  return view_direction_;
}

void SphericalHarmonicsGradient::set_view_direction(const Eigen::Vector3f& view_direction) {
  view_direction_ = view_direction;
}

std::optional<SphericalHarmonicsGradient> SphericalHarmonicsGradientCalculator::Run(
    const CoefficientRow& coefficients, int degree, const Eigen::Vector3f& view_direction_world,
    const Eigen::Vector3f& color_gradient) {
  if (degree < 0 || degree > geometry::SphericalHarmonicsBasisCalculator::kMaximumDegree_) {
    return std::nullopt;
  }
  const int basis_count = (degree + 1) * (degree + 1);
  if (coefficients.size() < static_cast<Eigen::Index>(kChannelCount_ * basis_count)) {
    return std::nullopt;
  }

  const float direction_norm = view_direction_world.norm();
  const bool has_direction = direction_norm > 0.0f;
  const Eigen::Vector3f direction = has_direction
                                        ? Eigen::Vector3f(view_direction_world / direction_norm)
                                        : Eigen::Vector3f::Zero();
  geometry::SphericalHarmonicsBasisCalculator::BasisDirectionGradients basis_gradient;
  const geometry::SphericalHarmonicsBasisCalculator::BasisValues basis =
      geometry::SphericalHarmonicsBasisCalculator::Run(direction, degree, &basis_gradient);

  Eigen::Vector3f raw_color = Eigen::Vector3f::Constant(kColorOffset_);
  for (int basis_index = 0; basis_index < basis_count; ++basis_index) {
    for (int channel = 0; channel < kChannelCount_; ++channel) {
      raw_color(channel) +=
          basis[basis_index] * coefficients(kChannelCount_ * basis_index + channel);
    }
  }
  Eigen::Vector3f raw_color_gradient = Eigen::Vector3f::Zero();
  for (int channel = 0; channel < kChannelCount_; ++channel) {
    if (raw_color(channel) > 0.0f) {
      raw_color_gradient(channel) = color_gradient(channel);
    }
  }

  SphericalHarmonicsGradient gradient;
  Eigen::RowVectorXf& coefficient_gradient = gradient.coefficients();
  coefficient_gradient = Eigen::RowVectorXf::Zero(coefficients.size());
  Eigen::Vector3f unit_direction_gradient = Eigen::Vector3f::Zero();
  for (int basis_index = 0; basis_index < basis_count; ++basis_index) {
    float basis_weight = 0.0f;
    for (int channel = 0; channel < kChannelCount_; ++channel) {
      coefficient_gradient(kChannelCount_ * basis_index + channel) =
          basis[basis_index] * raw_color_gradient(channel);
      basis_weight +=
          coefficients(kChannelCount_ * basis_index + channel) * raw_color_gradient(channel);
    }
    unit_direction_gradient += basis_weight * basis_gradient[basis_index];
  }
  if (has_direction) {
    gradient.view_direction() =
        (unit_direction_gradient - direction * direction.dot(unit_direction_gradient)) /
        direction_norm;
  }
  return gradient;
}

}  // namespace phase::core::geometry

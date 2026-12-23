#ifndef CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_GRADIENT_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_GRADIENT_CALCULATOR_H_

#include <optional>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class SphericalHarmonicsGradient {
 public:
  const Eigen::RowVectorXf& coefficients() const;
  Eigen::RowVectorXf& coefficients();
  void set_coefficients(const Eigen::RowVectorXf& coefficients);
  const Eigen::Vector3f& view_direction() const;
  Eigen::Vector3f& view_direction();
  void set_view_direction(const Eigen::Vector3f& view_direction);

 private:
  Eigen::RowVectorXf coefficients_;
  Eigen::Vector3f view_direction_ = Eigen::Vector3f::Zero();
};

class SphericalHarmonicsGradientCalculator {
 public:
  using CoefficientRow = Eigen::Ref<const Eigen::RowVectorXf, 0, Eigen::InnerStride<>>;

  static std::optional<SphericalHarmonicsGradient> Run(const CoefficientRow& coefficients,
                                                       int degree,
                                                       const Eigen::Vector3f& view_direction_world,
                                                       const Eigen::Vector3f& color_gradient);

 private:
  static constexpr int kChannelCount_ = 3;
  static constexpr float kColorOffset_ = 0.5f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_GRADIENT_CALCULATOR_H_

#ifndef CORE_GEOMETRY_SPLATTING_CONIC_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_CONIC_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class ScreenConic {
 public:
  const Eigen::Vector3f& conic() const;
  Eigen::Vector3f& conic();
  void set_conic(const Eigen::Vector3f& conic);
  float determinant() const;
  void set_determinant(float determinant);
  float radius_pixels() const;
  void set_radius_pixels(float radius_pixels);
  bool is_valid() const;
  void set_is_valid(bool is_valid);

 private:
  Eigen::Vector3f conic_ = Eigen::Vector3f::Zero();
  float determinant_ = 0.0f;
  float radius_pixels_ = 0.0f;
  bool is_valid_ = false;
};

class ConicCalculator {
 public:
  static ScreenConic Run(const Eigen::Matrix2f& covariance);

 private:
  static constexpr float kSigmaExtent_ = 3.0f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_CONIC_CALCULATOR_H_

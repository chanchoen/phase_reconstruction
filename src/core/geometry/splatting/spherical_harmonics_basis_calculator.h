#ifndef CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_BASIS_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_BASIS_CALCULATOR_H_

#include <array>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class SphericalHarmonicsBasisCalculator {
 public:
  static constexpr int kMaximumDegree_ = 3;
  static constexpr int kMaximumBasisCount_ = (kMaximumDegree_ + 1) * (kMaximumDegree_ + 1);
  static constexpr double kDegreeZeroBasis_ = 0.28209479177387814;

  using BasisValues = std::array<float, kMaximumBasisCount_>;
  using BasisDirectionGradients = std::array<Eigen::Vector3f, kMaximumBasisCount_>;

  static BasisValues Run(const Eigen::Vector3f& direction, int degree,
                         BasisDirectionGradients* direction_gradients = nullptr);

 private:
  static constexpr BasisValues kBasisNormalization_ = {
      0.28209479177387814f, -0.4886025119029199f, 0.4886025119029199f,  -0.4886025119029199f,
      1.0925484305920792f,  -1.0925484305920792f, 0.31539156525252005f, -1.0925484305920792f,
      0.5462742152960396f,  -0.5900435899266435f, 2.890611442640554f,   -0.4570457994644658f,
      0.3731763325901154f,  -0.4570457994644658f, 1.445305721320277f,   -0.5900435899266435f};

  static void CalculateDirectionGradients(const Eigen::Vector3f& direction, int degree,
                                          BasisDirectionGradients* direction_gradients);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_BASIS_CALCULATOR_H_

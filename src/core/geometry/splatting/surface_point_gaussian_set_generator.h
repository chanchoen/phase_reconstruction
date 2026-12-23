#ifndef CORE_GEOMETRY_SPLATTING_SURFACE_POINT_GAUSSIAN_SET_GENERATOR_H_
#define CORE_GEOMETRY_SPLATTING_SURFACE_POINT_GAUSSIAN_SET_GENERATOR_H_

#include <cstdint>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {

class SurfacePointGaussianSetGenerator {
 public:
  using ColorMatrix = Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>;

  static domain::splat::GaussianSet Run(const Eigen::MatrixXf& positions, const ColorMatrix& colors,
                                        float spacing);

  static constexpr float kOpacity_ = 0.95f;

 private:
  static constexpr float kColorScale_ = 255.0f;
  static constexpr float kGray_ = 0.5f;

  static bool IsValidInput(const Eigen::MatrixXf& positions, float spacing);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_SURFACE_POINT_GAUSSIAN_SET_GENERATOR_H_

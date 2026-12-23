#ifndef CORE_GEOMETRY_SAMPLING_SPARSE_POINT_COLOR_CALCULATOR_H_
#define CORE_GEOMETRY_SAMPLING_SPARSE_POINT_COLOR_CALCULATOR_H_

#include <cstdint>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/rendered_image.h"

namespace phase::core::geometry {

class SparsePointColorCalculator {
 public:
  static Eigen::Matrix<std::uint8_t, 1, 3> Run(const domain::frame::RenderedImage& target,
                                               const Eigen::Vector2f& normalized_position);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_SPARSE_POINT_COLOR_CALCULATOR_H_

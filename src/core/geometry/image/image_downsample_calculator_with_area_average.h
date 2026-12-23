#ifndef CORE_GEOMETRY_IMAGE_IMAGE_DOWNSAMPLE_CALCULATOR_WITH_AREA_AVERAGE_H_
#define CORE_GEOMETRY_IMAGE_IMAGE_DOWNSAMPLE_CALCULATOR_WITH_AREA_AVERAGE_H_

#include <memory>
#include <utility>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {
class ImageDownsampleCalculatorWithAreaAverage {
 public:
  static std::shared_ptr<Eigen::MatrixXf> Run(const Eigen::MatrixXf& image, int max_long_side);
  static std::pair<Eigen::Index, Eigen::Index> CalculateSize(Eigen::Index rows, Eigen::Index cols,
                                                             int max_long_side);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_IMAGE_DOWNSAMPLE_CALCULATOR_WITH_AREA_AVERAGE_H_

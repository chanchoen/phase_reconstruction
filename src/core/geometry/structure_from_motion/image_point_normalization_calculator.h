#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_IMAGE_POINT_NORMALIZATION_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_IMAGE_POINT_NORMALIZATION_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class NormalizedImagePoints {
 public:
  using Points = Eigen::Matrix<double, Eigen::Dynamic, 2>;

  const Points& points() const;
  Points& points();
  void set_points(const Points& points);
  const Eigen::Matrix3d& normalized_from_image() const;
  void set_normalized_from_image(const Eigen::Matrix3d& normalized_from_image);

 private:
  Points points_;
  Eigen::Matrix3d normalized_from_image_ = Eigen::Matrix3d::Identity();
};

class ImagePointNormalizationCalculator {
 public:
  static NormalizedImagePoints Run(const NormalizedImagePoints::Points& points);

 private:
  static constexpr double kMinMeanDistance_ = 1e-12;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_IMAGE_POINT_NORMALIZATION_CALCULATOR_H_

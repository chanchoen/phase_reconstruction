#include "core/geometry/structure_from_motion/image_point_normalization_calculator.h"

#include <cmath>

namespace phase::core::geometry {

const NormalizedImagePoints::Points& NormalizedImagePoints::points() const {
  return points_;
}

NormalizedImagePoints::Points& NormalizedImagePoints::points() {
  return points_;
}

void NormalizedImagePoints::set_points(const Points& points) {
  points_ = points;
}

const Eigen::Matrix3d& NormalizedImagePoints::normalized_from_image() const {
  return normalized_from_image_;
}

void NormalizedImagePoints::set_normalized_from_image(
    const Eigen::Matrix3d& normalized_from_image) {
  normalized_from_image_ = normalized_from_image;
}

NormalizedImagePoints ImagePointNormalizationCalculator::Run(
    const NormalizedImagePoints::Points& points) {
  NormalizedImagePoints normalized;
  if (points.rows() == 0) {
    return normalized;
  }
  const Eigen::RowVector2d center = points.colwise().mean();
  const double mean_distance = (points.rowwise() - center).rowwise().norm().mean();
  const double scale = mean_distance > kMinMeanDistance_ ? std::sqrt(2.0) / mean_distance : 1.0;
  normalized.points() = (points.rowwise() - center) * scale;
  Eigen::Matrix3d normalized_from_image = Eigen::Matrix3d::Identity();
  normalized_from_image(0, 0) = scale;
  normalized_from_image(1, 1) = scale;
  normalized_from_image(0, 2) = -scale * center(0);
  normalized_from_image(1, 2) = -scale * center(1);
  normalized.set_normalized_from_image(normalized_from_image);
  return normalized;
}

}  // namespace phase::core::geometry

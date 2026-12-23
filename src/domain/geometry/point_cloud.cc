#include "domain/geometry/point_cloud.h"

namespace phase::domain::geometry {

Eigen::Index PointCloud::size() const {
  return positions_.rows();
}

bool PointCloud::has_colors() const {
  return colors_.rows() > 0;
}

bool PointCloud::has_normals() const {
  return normals_.rows() > 0;
}

bool PointCloud::IsValid() const {
  const Eigen::Index count = positions_.rows();
  return (positions_.cols() == 3 || count == 0) &&
         (colors_.rows() == 0 || colors_.rows() == count) &&
         (normals_.rows() == 0 || (normals_.rows() == count && normals_.cols() == 3)) &&
         positions_.allFinite() && normals_.allFinite();
}

const Eigen::MatrixXf& PointCloud::positions() const {
  return positions_;
}

Eigen::MatrixXf& PointCloud::positions() {
  return positions_;
}

const PointCloud::ColorMatrix& PointCloud::colors() const {
  return colors_;
}

PointCloud::ColorMatrix& PointCloud::colors() {
  return colors_;
}

const Eigen::MatrixXf& PointCloud::normals() const {
  return normals_;
}

Eigen::MatrixXf& PointCloud::normals() {
  return normals_;
}

}  // namespace phase::domain::geometry

#ifndef DOMAIN_GEOMETRY_POINT_CLOUD_H_
#define DOMAIN_GEOMETRY_POINT_CLOUD_H_

#include <cstdint>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/geometry/geometry_object.h"

namespace phase::domain::geometry {

class PointCloud : public GeometryObject {
 public:
  using ColorMatrix = Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>;

  Eigen::Index size() const override;
  bool has_colors() const;
  bool has_normals() const;

  bool IsValid() const override;

  const Eigen::MatrixXf& positions() const;
  Eigen::MatrixXf& positions();
  const ColorMatrix& colors() const;
  ColorMatrix& colors();
  const Eigen::MatrixXf& normals() const;
  Eigen::MatrixXf& normals();

 private:
  Eigen::MatrixXf positions_;
  ColorMatrix colors_;
  Eigen::MatrixXf normals_;
};

}  // namespace phase::domain::geometry

#endif  // DOMAIN_GEOMETRY_POINT_CLOUD_H_

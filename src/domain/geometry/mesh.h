#ifndef DOMAIN_GEOMETRY_MESH_H_
#define DOMAIN_GEOMETRY_MESH_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/geometry/geometry_object.h"

namespace phase::domain::geometry {

class Mesh : public GeometryObject {
 public:
  using ColorMatrix = Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>;

  Eigen::Index size() const override;
  bool has_normals() const;
  bool has_colors() const;
  bool has_texture_coordinates() const;

  bool IsValid() const override;

  bool HasValidVertexAttributes() const;

  const Eigen::MatrixXf& points() const;
  Eigen::MatrixXf& points();
  const std::vector<std::uint32_t>& indices() const;
  std::vector<std::uint32_t>& indices();
  const Eigen::MatrixXf& normals() const;
  Eigen::MatrixXf& normals();
  const ColorMatrix& colors() const;
  ColorMatrix& colors();
  const Eigen::MatrixXf& texture_coordinates() const;
  Eigen::MatrixXf& texture_coordinates();

 private:
  Eigen::MatrixXf points_;
  std::vector<std::uint32_t> indices_;
  Eigen::MatrixXf normals_;
  ColorMatrix colors_;
  Eigen::MatrixXf texture_coordinates_;
};

}  // namespace phase::domain::geometry

#endif  // DOMAIN_GEOMETRY_MESH_H_

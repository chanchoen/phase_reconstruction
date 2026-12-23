#include "domain/geometry/mesh.h"

namespace phase::domain::geometry {

Eigen::Index Mesh::size() const {
  return points_.rows();
}

bool Mesh::has_normals() const {
  return normals_.rows() > 0;
}

bool Mesh::has_colors() const {
  return colors_.rows() > 0;
}

bool Mesh::has_texture_coordinates() const {
  return texture_coordinates_.rows() > 0;
}

bool Mesh::IsValid() const {
  if (!(points_.cols() == 3 || points_.rows() == 0) || !points_.allFinite() ||
      indices_.size() % 3 != 0) {
    return false;
  }
  for (const std::uint32_t index : indices_) {
    if (static_cast<Eigen::Index>(index) >= points_.rows()) {
      return false;
    }
  }
  return HasValidVertexAttributes();
}

bool Mesh::HasValidVertexAttributes() const {
  const Eigen::Index count = points_.rows();
  return (normals_.rows() == 0 || (normals_.rows() == count && normals_.cols() == 3)) &&
         (colors_.rows() == 0 || colors_.rows() == count) &&
         (texture_coordinates_.rows() == 0 ||
          (texture_coordinates_.rows() == count && texture_coordinates_.cols() == 2)) &&
         normals_.allFinite() && texture_coordinates_.allFinite();
}

const Eigen::MatrixXf& Mesh::points() const {
  return points_;
}

Eigen::MatrixXf& Mesh::points() {
  return points_;
}

const std::vector<std::uint32_t>& Mesh::indices() const {
  return indices_;
}

std::vector<std::uint32_t>& Mesh::indices() {
  return indices_;
}

const Eigen::MatrixXf& Mesh::normals() const {
  return normals_;
}

Eigen::MatrixXf& Mesh::normals() {
  return normals_;
}

const Mesh::ColorMatrix& Mesh::colors() const {
  return colors_;
}

Mesh::ColorMatrix& Mesh::colors() {
  return colors_;
}

const Eigen::MatrixXf& Mesh::texture_coordinates() const {
  return texture_coordinates_;
}

Eigen::MatrixXf& Mesh::texture_coordinates() {
  return texture_coordinates_;
}

}  // namespace phase::domain::geometry

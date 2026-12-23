#include "core/io/ply/mesh_ply_writer.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>

namespace phase::core::io {

bool MeshPlyWriter::Run(const domain::geometry::Mesh& mesh, const std::filesystem::path& path) {
  static_assert(std::endian::native == std::endian::little);
  if (!mesh.IsValid() || mesh.points().rows() == 0) {
    return false;
  }
  std::ofstream stream(path, std::ios::binary | std::ios::trunc);
  if (!stream) {
    return false;
  }
  try {
    WriteMesh(mesh, &stream);
  } catch (const std::exception&) {
    return false;
  }
  stream.close();
  return static_cast<bool>(stream);
}

void MeshPlyWriter::WriteMesh(const domain::geometry::Mesh& mesh, std::ostream* stream) {
  tinyply::PlyFile file;
  AddFloatColumns(mesh.points(), {"x", "y", "z"}, &file);
  if (mesh.has_normals()) {
    AddFloatColumns(mesh.normals(), {"nx", "ny", "nz"}, &file);
  }
  if (mesh.has_colors()) {
    AddColorColumns(mesh.colors(), &file);
  }
  if (mesh.has_texture_coordinates()) {
    AddFloatColumns(mesh.texture_coordinates(), {"s", "t"}, &file);
  }
  if (!mesh.indices().empty()) {
    AddFaces(mesh.indices(), &file);
  }
  file.write(*stream, true);
}

void MeshPlyWriter::AddFloatColumns(const Eigen::MatrixXf& matrix,
                                    const std::vector<std::string>& names, tinyply::PlyFile* file) {
  const std::size_t count = static_cast<std::size_t>(matrix.rows());
  for (std::size_t column = 0; column < names.size(); ++column) {
    file->add_properties_to_element(
        "vertex", {names[column]}, tinyply::Type::FLOAT32, count,
        reinterpret_cast<const std::uint8_t*>(matrix.col(static_cast<Eigen::Index>(column)).data()),
        tinyply::Type::INVALID, 0);
  }
}

void MeshPlyWriter::AddColorColumns(const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& colors,
                                    tinyply::PlyFile* file) {
  const std::size_t count = static_cast<std::size_t>(colors.rows());
  const char* const names[] = {"red", "green", "blue"};
  for (int channel = 0; channel < 3; ++channel) {
    file->add_properties_to_element("vertex", {names[channel]}, tinyply::Type::UINT8, count,
                                    colors.col(channel).data(), tinyply::Type::INVALID, 0);
  }
}

void MeshPlyWriter::AddFaces(const std::vector<std::uint32_t>& indices, tinyply::PlyFile* file) {
  file->add_properties_to_element("face", {"vertex_indices"}, tinyply::Type::UINT32,
                                  indices.size() / kTriangleCornerCount_,
                                  reinterpret_cast<const std::uint8_t*>(indices.data()),
                                  tinyply::Type::UINT8, kTriangleCornerCount_);
}

}  // namespace phase::core::io

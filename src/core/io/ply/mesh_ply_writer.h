#ifndef CORE_IO_PLY_MESH_PLY_WRITER_H_
#define CORE_IO_PLY_MESH_PLY_WRITER_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <ostream>
#include <string>
#include <vector>

#include "domain/geometry/mesh.h"
#include "wrapped_external/tinyply_include.h"

namespace phase::core::io {

class MeshPlyWriter {
 public:
  static bool Run(const domain::geometry::Mesh& mesh, const std::filesystem::path& path);

 private:
  static void WriteMesh(const domain::geometry::Mesh& mesh, std::ostream* stream);
  static void AddFloatColumns(const Eigen::MatrixXf& matrix, const std::vector<std::string>& names,
                              tinyply::PlyFile* file);
  static void AddColorColumns(const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& colors,
                              tinyply::PlyFile* file);
  static void AddFaces(const std::vector<std::uint32_t>& indices, tinyply::PlyFile* file);

  static constexpr std::size_t kTriangleCornerCount_ = 3;
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_MESH_PLY_WRITER_H_

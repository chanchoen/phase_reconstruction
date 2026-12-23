#ifndef CORE_IO_PLY_MESH_PLY_READER_H_
#define CORE_IO_PLY_MESH_PLY_READER_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <istream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/io/ply/ply_ascii_column_reader.h"
#include "domain/geometry/mesh.h"
#include "wrapped_external/tinyply_include.h"

namespace phase::core::io {

class MeshPlyReader {
 public:
  static std::shared_ptr<domain::geometry::Mesh> Run(const std::filesystem::path& path);

 private:
  using NameGroup = std::vector<std::string>;

  struct Layout {
    NameGroup positions;
    NameGroup normals;
    NameGroup colors;
    NameGroup texture_coordinates;
    std::string face_property;
    tinyply::Type color_type = tinyply::Type::UINT8;
    std::size_t vertex_count = 0;
    std::size_t face_count = 0;
  };

  static std::optional<domain::geometry::Mesh> ReadMesh(std::istream* stream);
  static std::optional<Layout> CalculateLayout(const std::vector<tinyply::PlyElement>& elements);
  static NameGroup FindFirstGroup(const tinyply::PlyElement& element,
                                  const std::vector<NameGroup>& candidates);
  static std::string FindFaceProperty(const tinyply::PlyElement& face);
  static const tinyply::PlyProperty* FindProperty(const tinyply::PlyElement& element,
                                                  std::string_view name);
  static const tinyply::PlyElement* FindElement(const std::vector<tinyply::PlyElement>& elements,
                                                std::string_view name);
  static std::vector<PlyColumnRequest> CalculateRequests(const Layout& layout);
  static PlyColumnRequest CreateRequest(const char* element, const std::string& property);
  static std::optional<PlyValueColumns> ReadBinaryColumns(
      tinyply::PlyFile* file, std::istream* stream, const std::vector<PlyColumnRequest>& requests);
  static std::vector<double> CalculateValues(const std::shared_ptr<tinyply::PlyData>& data);
  static std::vector<double> CalculateCountPrefixedLists(const std::vector<double>& values,
                                                         std::size_t list_count);
  static double CalculateValue(const std::uint8_t* bytes, tinyply::Type type);
  static std::size_t CalculateStride(tinyply::Type type);
  static std::optional<domain::geometry::Mesh> CalculateMesh(const Layout& layout,
                                                             const PlyValueColumns& columns);
  static bool HasVertexCount(const NameGroup& names, std::size_t count,
                             const PlyValueColumns& columns);
  static Eigen::MatrixXf CalculateFloatColumns(const NameGroup& names, std::size_t count,
                                               const PlyValueColumns& columns);
  static Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> CalculateColors(
      const Layout& layout, const PlyValueColumns& columns);
  static std::optional<std::vector<std::uint32_t>> CalculateTriangles(
      const std::vector<double>& count_prefixed_faces, std::size_t face_count);
  static bool IsVertexIndex(double value);
  static std::uint8_t CalculateColorByte(double value, tinyply::Type type);

  static constexpr const char* kVertexElement_ = "vertex";
  static constexpr const char* kFaceElement_ = "face";
  static constexpr double kColorByteScale_ = 255.0;
  static constexpr double kUint16PerByte_ = 257.0;
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_MESH_PLY_READER_H_

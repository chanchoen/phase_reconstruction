#ifndef CORE_IO_PLY_POINT_CLOUD_PLY_READER_H_
#define CORE_IO_PLY_POINT_CLOUD_PLY_READER_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/io/ply/ply_header_reader.h"
#include "core/io/ply/ply_vertex_reader.h"
#include "domain/geometry/point_cloud.h"

namespace phase::core::io {

class PointCloudPlyReader {
 public:
  static std::shared_ptr<domain::geometry::PointCloud> Run(
      const std::filesystem::path& path, std::uint64_t* skipped_point_count = nullptr);

 private:
  using PropertyNames = std::array<const char*, 3>;

  struct Layout {
    std::array<int, 3> position = {-1, -1, -1};
    std::array<int, 3> color = {-1, -1, -1};
    std::array<int, 3> normal = {-1, -1, -1};

    bool has_colors() const;
    bool has_normals() const;
  };

  static const PlyElement* FindReadableVertex(const PlyHeader& header);
  static std::optional<Layout> ResolveLayout(const PlyElement& vertex);
  static std::optional<std::array<int, 3>> FindColorTriple(const PlyElement& vertex);
  static std::optional<std::array<int, 3>> FindTriple(const PlyElement& vertex,
                                                      const PropertyNames& names);
  static std::vector<std::string> ListPropertyNames(const PlyElement& vertex, const Layout& layout);
  static std::shared_ptr<domain::geometry::PointCloud> AssemblePointCloud(
      const std::vector<PlyColumn>& columns, const Layout& layout, Eigen::Index count,
      std::uint64_t* skipped);
  static std::shared_ptr<domain::geometry::PointCloud> AllocatePointCloud(Eigen::Index count,
                                                                          const Layout& layout);
  static bool CopyPoint(const std::vector<PlyColumn>& columns, const Layout& layout,
                        std::size_t source, Eigen::Index target,
                        domain::geometry::PointCloud* cloud);
  static void CopyColor(const std::vector<PlyColumn>& columns, std::size_t source,
                        Eigen::Index target, domain::geometry::PointCloud* cloud);
  static void CopyNormal(const std::vector<PlyColumn>& columns, std::size_t first_column,
                         std::size_t source, Eigen::Index target,
                         domain::geometry::PointCloud* cloud);
  static void ShrinkPointCloud(Eigen::Index kept, const Layout& layout,
                               domain::geometry::PointCloud* cloud);
  static std::uint8_t ColorChannel(double value, PlyScalarType type);

  static constexpr PropertyNames kPositionNames_ = {"x", "y", "z"};
  static constexpr std::array<PropertyNames, 3> kColorNames_ = {
      PropertyNames{"red", "green", "blue"}, PropertyNames{"r", "g", "b"},
      PropertyNames{"diffuse_red", "diffuse_green", "diffuse_blue"}};
  static constexpr PropertyNames kNormalNames_ = {"nx", "ny", "nz"};
  static constexpr std::size_t kColorFirstColumn_ = 3;
  static constexpr double kByteMaximum_ = 255.0;
  static constexpr double kUint16PerByte_ = 257.0;
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_POINT_CLOUD_PLY_READER_H_

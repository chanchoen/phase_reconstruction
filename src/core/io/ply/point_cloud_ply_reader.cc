#include "core/io/ply/point_cloud_ply_reader.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace phase::core::io {

std::shared_ptr<domain::geometry::PointCloud> PointCloudPlyReader::Run(
    const std::filesystem::path& path, std::uint64_t* skipped_point_count) {
  const std::optional<PlyHeader> header = PlyHeaderReader::Run(path);
  if (!header) {
    return nullptr;
  }
  const PlyElement* vertex = FindReadableVertex(*header);
  if (vertex == nullptr) {
    return nullptr;
  }
  const std::optional<Layout> layout = ResolveLayout(*vertex);
  if (!layout) {
    return nullptr;
  }
  const std::optional<std::vector<PlyColumn>> columns =
      PlyVertexReader::Run(path, *header, ListPropertyNames(*vertex, *layout));
  if (!columns) {
    return nullptr;
  }
  std::uint64_t skipped = 0;
  std::shared_ptr<domain::geometry::PointCloud> cloud =
      AssemblePointCloud(*columns, *layout, static_cast<Eigen::Index>(vertex->count()), &skipped);
  if (!cloud->IsValid()) {
    return nullptr;
  }
  if (skipped_point_count != nullptr) {
    *skipped_point_count = skipped;
  }
  return cloud;
}

const PlyElement* PointCloudPlyReader::FindReadableVertex(const PlyHeader& header) {
  const PlyElement* vertex = header.FindElement("vertex");
  if (vertex == nullptr ||
      vertex->count() > static_cast<std::uint64_t>(std::numeric_limits<Eigen::Index>::max())) {
    return nullptr;
  }
  return vertex;
}

std::optional<PointCloudPlyReader::Layout> PointCloudPlyReader::ResolveLayout(
    const PlyElement& vertex) {
  const std::optional<std::array<int, 3>> position = FindTriple(vertex, kPositionNames_);
  if (!position || (*position)[0] < 0) {
    return std::nullopt;
  }
  const std::optional<std::array<int, 3>> color = FindColorTriple(vertex);
  if (!color) {
    return std::nullopt;
  }
  const std::optional<std::array<int, 3>> normal = FindTriple(vertex, kNormalNames_);
  if (!normal) {
    return std::nullopt;
  }
  return Layout{*position, *color, *normal};
}

std::optional<std::array<int, 3>> PointCloudPlyReader::FindColorTriple(const PlyElement& vertex) {
  for (const PropertyNames& names : kColorNames_) {
    const std::optional<std::array<int, 3>> color = FindTriple(vertex, names);
    if (!color || (*color)[0] >= 0) {
      return color;
    }
  }
  return std::array<int, 3>{-1, -1, -1};
}

std::optional<std::array<int, 3>> PointCloudPlyReader::FindTriple(const PlyElement& vertex,
                                                                  const PropertyNames& names) {
  std::array<int, 3> indices = {-1, -1, -1};
  int found = 0;
  const std::vector<PlyProperty>& properties = vertex.properties();
  for (std::size_t axis = 0; axis < 3; ++axis) {
    for (std::size_t index = 0; index < properties.size(); ++index) {
      if (properties[index].name() == names[axis]) {
        if (properties[index].is_list()) {
          return std::nullopt;
        }
        indices[axis] = static_cast<int>(index);
        ++found;
      }
    }
  }
  if (found != 0 && found != 3) {
    return std::nullopt;
  }
  return indices;
}

std::vector<std::string> PointCloudPlyReader::ListPropertyNames(const PlyElement& vertex,
                                                                const Layout& layout) {
  std::vector<std::string> names;
  const std::vector<PlyProperty>& properties = vertex.properties();
  for (const std::array<int, 3>& triple : {layout.position, layout.color, layout.normal}) {
    if (triple[0] < 0) {
      continue;
    }
    for (const int index : triple) {
      names.push_back(properties[static_cast<std::size_t>(index)].name());
    }
  }
  return names;
}

std::shared_ptr<domain::geometry::PointCloud> PointCloudPlyReader::AssemblePointCloud(
    const std::vector<PlyColumn>& columns, const Layout& layout, Eigen::Index count,
    std::uint64_t* skipped) {
  std::shared_ptr<domain::geometry::PointCloud> cloud = AllocatePointCloud(count, layout);
  Eigen::Index kept = 0;
  for (Eigen::Index row = 0; row < count; ++row) {
    if (!CopyPoint(columns, layout, static_cast<std::size_t>(row), kept, cloud.get())) {
      ++*skipped;
      continue;
    }
    ++kept;
  }
  ShrinkPointCloud(kept, layout, cloud.get());
  return cloud;
}

std::shared_ptr<domain::geometry::PointCloud> PointCloudPlyReader::AllocatePointCloud(
    Eigen::Index count, const Layout& layout) {
  std::shared_ptr<domain::geometry::PointCloud> cloud =
      std::make_shared<domain::geometry::PointCloud>();
  cloud->positions().resize(count, 3);
  cloud->colors().resize(layout.has_colors() ? count : 0, 3);
  cloud->normals().resize(layout.has_normals() ? count : 0, 3);
  return cloud;
}

bool PointCloudPlyReader::CopyPoint(const std::vector<PlyColumn>& columns, const Layout& layout,
                                    std::size_t source, Eigen::Index target,
                                    domain::geometry::PointCloud* cloud) {
  Eigen::RowVector3f position;
  for (int axis = 0; axis < 3; ++axis) {
    position(axis) =
        static_cast<float>(PlyVertexReader::Value(columns[static_cast<std::size_t>(axis)], source));
  }
  if (!position.allFinite()) {
    return false;
  }
  cloud->positions().row(target) = position;
  if (layout.has_colors()) {
    CopyColor(columns, source, target, cloud);
  }
  if (layout.has_normals()) {
    const std::size_t normal_column =
        layout.has_colors() ? kColorFirstColumn_ + 3 : kColorFirstColumn_;
    CopyNormal(columns, normal_column, source, target, cloud);
  }
  return true;
}

void PointCloudPlyReader::CopyColor(const std::vector<PlyColumn>& columns, std::size_t source,
                                    Eigen::Index target, domain::geometry::PointCloud* cloud) {
  for (int channel = 0; channel < 3; ++channel) {
    const PlyColumn& column = columns[kColorFirstColumn_ + static_cast<std::size_t>(channel)];
    cloud->colors()(target, channel) =
        ColorChannel(PlyVertexReader::Value(column, source), column.type());
  }
}

void PointCloudPlyReader::CopyNormal(const std::vector<PlyColumn>& columns,
                                     std::size_t first_column, std::size_t source,
                                     Eigen::Index target, domain::geometry::PointCloud* cloud) {
  double normal[3];
  for (int axis = 0; axis < 3; ++axis) {
    normal[axis] =
        PlyVertexReader::Value(columns[first_column + static_cast<std::size_t>(axis)], source);
  }
  const double length =
      std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
  const bool is_usable = std::isfinite(length) && length > 0.0;
  for (int axis = 0; axis < 3; ++axis) {
    cloud->normals()(target, axis) = is_usable ? static_cast<float>(normal[axis] / length) : 0.0f;
  }
}

void PointCloudPlyReader::ShrinkPointCloud(Eigen::Index kept, const Layout& layout,
                                           domain::geometry::PointCloud* cloud) {
  cloud->positions().conservativeResize(kept, 3);
  if (layout.has_colors()) {
    cloud->colors().conservativeResize(kept, 3);
  }
  if (layout.has_normals()) {
    cloud->normals().conservativeResize(kept, 3);
  }
}

std::uint8_t PointCloudPlyReader::ColorChannel(double value, PlyScalarType type) {
  if (!std::isfinite(value)) {
    return 0;
  }
  double scaled = value;
  if (type == PlyScalarType::kFloat32 || type == PlyScalarType::kFloat64) {
    scaled = std::round(value * kByteMaximum_);
  } else if (type == PlyScalarType::kUint16) {
    scaled = std::round(value / kUint16PerByte_);
  }
  return static_cast<std::uint8_t>(std::clamp(scaled, 0.0, kByteMaximum_));
}

bool PointCloudPlyReader::Layout::has_colors() const {
  return color[0] >= 0;
}

bool PointCloudPlyReader::Layout::has_normals() const {
  return normal[0] >= 0;
}

}  // namespace phase::core::io

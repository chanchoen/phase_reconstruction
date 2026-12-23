#include "apps/cli/dense_point_ply_file.h"

#include <cstdint>
#include <exception>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>

namespace phase::apps::cli {

bool DensePointPlyFile::Write(const domain::geometry::PointCloud& points, float point_spacing,
                              const std::filesystem::path& path,
                              const Eigen::Matrix3f& aligned_from_input) {
  std::error_code error;
  if (path.has_parent_path()) {
    std::filesystem::create_directories(path.parent_path(), error);
  }
  std::ofstream stream(path, std::ios::binary);
  if (!stream) {
    return false;
  }
  const Eigen::Index count = points.size();
  const bool has_colors = points.has_colors();
  std::ostringstream header;
  header << "ply\nformat binary_little_endian 1.0\n"
         << kSpacingComment_ << std::setprecision(std::numeric_limits<float>::max_digits10)
         << point_spacing << "\n"
         << "element vertex " << count << "\n"
         << "property float x\nproperty float y\nproperty float z\n";
  if (has_colors) {
    header << "property uchar red\nproperty uchar green\nproperty uchar blue\n";
  }
  header << "end_header\n";
  stream << header.str();
  for (Eigen::Index row = 0; row < count; ++row) {
    // Save points in the dataset frame so other tools and train --init see the same coordinates.
    const Eigen::RowVector3f position = points.positions().row(row) * aligned_from_input;
    for (int axis = 0; axis < 3; ++axis) {
      const float value = position(axis);
      stream.write(reinterpret_cast<const char*>(&value), sizeof(value));
    }
    if (has_colors) {
      for (int channel = 0; channel < 3; ++channel) {
        const std::uint8_t value = points.colors()(row, channel);
        stream.write(reinterpret_cast<const char*>(&value), sizeof(value));
      }
    }
  }
  stream.close();
  return static_cast<bool>(stream);
}

std::optional<float> DensePointPlyFile::ReadPointSpacing(const std::filesystem::path& path) {
  std::ifstream stream(path, std::ios::binary);
  const std::string prefix = kSpacingComment_;
  std::string line;
  for (int index = 0; index < kMaxHeaderLines_ && std::getline(stream, line); ++index) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line == "end_header") {
      break;
    }
    if (line.rfind(prefix, 0) == 0) {
      try {
        const float spacing = std::stof(line.substr(prefix.size()));
        return spacing > 0.0f ? std::optional<float>(spacing) : std::nullopt;
      } catch (const std::exception&) {
        return std::nullopt;
      }
    }
  }
  return std::nullopt;
}

}  // namespace phase::apps::cli

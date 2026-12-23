#ifndef APPS_CLI_DENSE_POINT_PLY_FILE_H_
#define APPS_CLI_DENSE_POINT_PLY_FILE_H_

#include <filesystem>
#include <optional>

#include "domain/geometry/point_cloud.h"

namespace phase::apps::cli {

// The depth command's output: a binary little-endian PLY of x, y, z (float) and red, green, blue
// (uchar), with the point spacing the points were thinned to in a header comment
// ("comment phase_point_spacing <metres>"). train --init reads the spacing back: the start
// points are chosen on a voxel grid of twice that spacing, as in the in-memory run.
class DensePointPlyFile {
 public:
  static bool Write(const domain::geometry::PointCloud& points, float point_spacing,
                    const std::filesystem::path& path, const Eigen::Matrix3f& aligned_from_input);
  static std::optional<float> ReadPointSpacing(const std::filesystem::path& path);

  static constexpr const char* kSpacingComment_ = "comment phase_point_spacing ";

 private:
  static constexpr int kMaxHeaderLines_ = 64;
};

}  // namespace phase::apps::cli

#endif  // APPS_CLI_DENSE_POINT_PLY_FILE_H_

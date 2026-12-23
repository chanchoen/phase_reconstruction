#include "core/geometry/sampling/sparse_point_calculator_with_depth_back_projection.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/geometry/sampling/sparse_point_color_calculator.h"

namespace phase::core::geometry {

int SparsePointSamplingOptions::points_per_view() const {
  return points_per_view_;
}

void SparsePointSamplingOptions::set_points_per_view(int points_per_view) {
  points_per_view_ = points_per_view;
}

float SparsePointSamplingOptions::min_depth() const {
  return min_depth_;
}

void SparsePointSamplingOptions::set_min_depth(float min_depth) {
  min_depth_ = min_depth;
}

float SparsePointSamplingOptions::max_depth() const {
  return max_depth_;
}

void SparsePointSamplingOptions::set_max_depth(float max_depth) {
  max_depth_ = max_depth;
}

std::shared_ptr<domain::geometry::PointCloud> SparsePointCalculatorWithDepthBackProjection::Run(
    const domain::frame::PinholeCamera& camera, const domain::frame::RenderedImage& target,
    const Eigen::MatrixXf& depth, const SparsePointSamplingOptions& options) {
  const int points_per_view = options.points_per_view();
  const float min_depth = options.min_depth();
  const float max_depth = options.max_depth();
  if (depth.size() == 0 || points_per_view < 1 || !(min_depth >= 0.0f) ||
      !(max_depth > min_depth)) {
    return nullptr;
  }
  const int depth_width = static_cast<int>(depth.cols());
  const int depth_height = static_cast<int>(depth.rows());
  const float view_aspect =
      static_cast<float>(camera.width()) / static_cast<float>(camera.height());
  const float depth_aspect = static_cast<float>(depth_width) / static_cast<float>(depth_height);
  if (std::abs(depth_aspect / view_aspect - 1.0f) > kMaxAspectMismatch_) {
    return nullptr;
  }
  const float scale_x = static_cast<float>(depth_width) / static_cast<float>(camera.width());
  const float scale_y = static_cast<float>(depth_height) / static_cast<float>(camera.height());
  const float fx = camera.fx() * scale_x;
  const float fy = camera.fy() * scale_y;
  const float cx = camera.cx() * scale_x;
  const float cy = camera.cy() * scale_y;
  const int step =
      std::max(1, static_cast<int>(std::floor(std::sqrt(static_cast<double>(depth_width) *
                                                        depth_height / points_per_view))));
  const Eigen::Matrix3f world_from_camera = camera.rotation_camera_from_world().transpose();
  const Eigen::Vector3f& translation_camera_from_world = camera.translation_camera_from_world();

  std::vector<Eigen::Vector3f> positions;
  std::vector<Eigen::Vector2f> normalized;
  for (int v = 0; v < depth_height; v += step) {
    for (int u = 0; u < depth_width; u += step) {
      const float z = depth(v, u);
      if (!(z >= min_depth && z <= max_depth) || z <= 0.0f) {
        continue;
      }
      const float pixel_x = static_cast<float>(u) + 0.5f;
      const float pixel_y = static_cast<float>(v) + 0.5f;
      const Eigen::Vector3f point_camera(z * (pixel_x - cx) / fx, z * (pixel_y - cy) / fy, z);
      positions.push_back(world_from_camera * (point_camera - translation_camera_from_world));
      normalized.emplace_back(pixel_x / static_cast<float>(depth_width),
                              pixel_y / static_cast<float>(depth_height));
    }
  }
  std::shared_ptr<domain::geometry::PointCloud> points =
      std::make_shared<domain::geometry::PointCloud>();
  Eigen::MatrixXf& point_positions = points->positions();
  domain::geometry::PointCloud::ColorMatrix& point_colors = points->colors();
  point_positions.resize(static_cast<Eigen::Index>(positions.size()), 3);
  point_colors.resize(static_cast<Eigen::Index>(positions.size()), 3);
  for (std::size_t index = 0; index < positions.size(); ++index) {
    const Eigen::Index row = static_cast<Eigen::Index>(index);
    point_positions.row(row) = positions[index].transpose();
    point_colors.row(row) = SparsePointColorCalculator::Run(target, normalized[index]);
  }
  return points;
}

}  // namespace phase::core::geometry

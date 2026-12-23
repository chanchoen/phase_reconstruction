#include "core/geometry/sampling/sparse_point_calculator_with_view_rays.h"

#include <random>

#include "core/geometry/sampling/sparse_point_color_calculator.h"
#include "core/geometry/sampling/unit_interval_calculator.h"

namespace phase::core::geometry {

std::shared_ptr<domain::geometry::PointCloud> SparsePointCalculatorWithViewRays::Run(
    const domain::frame::PinholeCamera& camera, const domain::frame::RenderedImage& target,
    std::uint32_t seed, const SparsePointSamplingOptions& options) {
  const int points_per_view = options.points_per_view();
  const float min_depth = options.min_depth();
  const float max_depth = options.max_depth();
  if (!camera.IsValid() || points_per_view < 1 || !(min_depth > 0.0f) || !(max_depth > min_depth)) {
    return nullptr;
  }
  std::mt19937 generator(seed);
  const Eigen::Matrix3f world_from_camera = camera.rotation_camera_from_world().transpose();
  std::shared_ptr<domain::geometry::PointCloud> points =
      std::make_shared<domain::geometry::PointCloud>();
  Eigen::MatrixXf& point_positions = points->positions();
  domain::geometry::PointCloud::ColorMatrix& point_colors = points->colors();
  point_positions.resize(points_per_view, 3);
  point_colors.resize(points_per_view, 3);
  const int width = camera.width();
  const int height = camera.height();
  const float fx = camera.fx();
  const float fy = camera.fy();
  const float cx = camera.cx();
  const float cy = camera.cy();
  const Eigen::Vector3f& translation_camera_from_world = camera.translation_camera_from_world();
  for (int index = 0; index < points_per_view; ++index) {
    const float normalized_x = UnitIntervalCalculator::Run(generator());
    const float normalized_y = UnitIntervalCalculator::Run(generator());
    const float depth =
        min_depth + (max_depth - min_depth) * UnitIntervalCalculator::Run(generator());
    const float pixel_x = normalized_x * static_cast<float>(width);
    const float pixel_y = normalized_y * static_cast<float>(height);
    const Eigen::Vector3f point_camera(depth * (pixel_x - cx) / fx, depth * (pixel_y - cy) / fy,
                                       depth);
    point_positions.row(index) =
        (world_from_camera * (point_camera - translation_camera_from_world)).transpose();
    point_colors.row(index) =
        SparsePointColorCalculator::Run(target, Eigen::Vector2f(normalized_x, normalized_y));
  }
  return points;
}

}  // namespace phase::core::geometry

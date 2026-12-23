#include "core/geometry/sampling/oriented_point_calculator_with_depth_back_projection.h"

#include <cmath>
#include <cstddef>

#include "wrapped_external/spatial_hash_include.h"

#include "core/geometry/projection/camera_pixel_back_projector.h"
#include "core/geometry/sampling/sparse_point_color_calculator.h"

namespace phase::core::geometry {

std::shared_ptr<domain::geometry::PointCloud> OrientedPointCalculatorWithDepthBackProjection::Run(
    const domain::frame::PinholeCamera& camera, const domain::frame::RenderedImage& target,
    const Eigen::MatrixXf& depth, const Eigen::MatrixXf& kept_depth, float cell_size) {
  if (!IsValidInput(camera, depth, kept_depth, cell_size)) {
    return nullptr;
  }
  const OrientedPixels pixels = CollectOrientedPixels(camera, depth, kept_depth, cell_size);
  return GeneratePointCloud(target, pixels);
}

bool OrientedPointCalculatorWithDepthBackProjection::IsValidInput(
    const domain::frame::PinholeCamera& camera, const Eigen::MatrixXf& depth,
    const Eigen::MatrixXf& kept_depth, float cell_size) {
  return depth.size() > 0 && kept_depth.rows() == depth.rows() &&
         kept_depth.cols() == depth.cols() &&
         static_cast<Eigen::Index>(camera.width()) == depth.cols() &&
         static_cast<Eigen::Index>(camera.height()) == depth.rows() && camera.fx() > 0.0f &&
         camera.fy() > 0.0f && cell_size > 0.0f && std::isfinite(cell_size);
}

OrientedPointCalculatorWithDepthBackProjection::OrientedPixels
OrientedPointCalculatorWithDepthBackProjection::CollectOrientedPixels(
    const domain::frame::PinholeCamera& camera, const Eigen::MatrixXf& depth,
    const Eigen::MatrixXf& kept_depth, float cell_size) {
  const Eigen::Matrix3f world_from_camera = camera.rotation_camera_from_world().transpose();
  const Eigen::Vector3f& translation_camera_from_world = camera.translation_camera_from_world();
  const spatial_hash::IndexGrid grid(cell_size);
  spatial_hash::IndexSet occupied_cells;
  OrientedPixels pixels;
  for (Eigen::Index row = 1; row + 1 < depth.rows(); ++row) {
    for (Eigen::Index column = 1; column + 1 < depth.cols(); ++column) {
      if (!(kept_depth(row, column) > 0.0f) || !HasDepthAround(depth, row, column)) {
        continue;
      }
      const std::optional<Eigen::Vector3f> camera_normal =
          CalculateCameraNormal(camera, depth, row, column);
      if (!camera_normal.has_value()) {
        continue;
      }
      const Eigen::Vector3f position =
          world_from_camera *
          (CalculateCameraPoint(camera, depth, row, column) - translation_camera_from_world);
      if (!occupied_cells.insert(grid.toIndex(position)).second) {
        continue;
      }
      pixels.positions.push_back(position);
      pixels.normals.push_back(world_from_camera * *camera_normal);
      pixels.image_positions.emplace_back(
          (static_cast<float>(column) + 0.5f) / static_cast<float>(depth.cols()),
          (static_cast<float>(row) + 0.5f) / static_cast<float>(depth.rows()));
    }
  }
  return pixels;
}

std::shared_ptr<domain::geometry::PointCloud>
OrientedPointCalculatorWithDepthBackProjection::GeneratePointCloud(
    const domain::frame::RenderedImage& target, const OrientedPixels& pixels) {
  std::shared_ptr<domain::geometry::PointCloud> points =
      std::make_shared<domain::geometry::PointCloud>();
  const Eigen::Index point_count = static_cast<Eigen::Index>(pixels.positions.size());
  Eigen::MatrixXf& positions = points->positions();
  domain::geometry::PointCloud::ColorMatrix& colors = points->colors();
  Eigen::MatrixXf& normals = points->normals();
  positions.resize(point_count, 3);
  colors.resize(point_count, 3);
  normals.resize(point_count, 3);
  for (std::size_t index = 0; index < pixels.positions.size(); ++index) {
    const Eigen::Index point_row = static_cast<Eigen::Index>(index);
    positions.row(point_row) = pixels.positions[index].transpose();
    normals.row(point_row) = pixels.normals[index].transpose();
    colors.row(point_row) = SparsePointColorCalculator::Run(target, pixels.image_positions[index]);
  }
  return points;
}

std::optional<Eigen::Vector3f>
OrientedPointCalculatorWithDepthBackProjection::CalculateCameraNormal(
    const domain::frame::PinholeCamera& camera, const Eigen::MatrixXf& depth, Eigen::Index row,
    Eigen::Index column) {
  const Eigen::Vector3f across = CalculateCameraPoint(camera, depth, row, column + 1) -
                                 CalculateCameraPoint(camera, depth, row, column - 1);
  const Eigen::Vector3f down = CalculateCameraPoint(camera, depth, row + 1, column) -
                               CalculateCameraPoint(camera, depth, row - 1, column);
  const Eigen::Vector3f normal = down.cross(across);
  const float length = normal.norm();
  if (!(length > 0.0f) || !std::isfinite(length)) {
    return std::nullopt;
  }
  return normal / length;
}

bool OrientedPointCalculatorWithDepthBackProjection::HasDepthAround(const Eigen::MatrixXf& depth,
                                                                    Eigen::Index row,
                                                                    Eigen::Index column) {
  return depth(row, column) > 0.0f && depth(row, column - 1) > 0.0f &&
         depth(row, column + 1) > 0.0f && depth(row - 1, column) > 0.0f &&
         depth(row + 1, column) > 0.0f;
}

Eigen::Vector3f OrientedPointCalculatorWithDepthBackProjection::CalculateCameraPoint(
    const domain::frame::PinholeCamera& camera, const Eigen::MatrixXf& depth, Eigen::Index row,
    Eigen::Index column) {
  return CameraPixelBackProjector::Run(camera, column, row, depth(row, column));
}

}  // namespace phase::core::geometry

#ifndef CORE_GEOMETRY_SAMPLING_ORIENTED_POINT_CALCULATOR_WITH_DEPTH_BACK_PROJECTION_H_
#define CORE_GEOMETRY_SAMPLING_ORIENTED_POINT_CALCULATOR_WITH_DEPTH_BACK_PROJECTION_H_

#include <memory>
#include <optional>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/geometry/point_cloud.h"

namespace phase::core::geometry {

class OrientedPointCalculatorWithDepthBackProjection {
 public:
  static std::shared_ptr<domain::geometry::PointCloud> Run(
      const domain::frame::PinholeCamera& camera, const domain::frame::RenderedImage& target,
      const Eigen::MatrixXf& depth, const Eigen::MatrixXf& kept_depth, float cell_size);

 private:
  struct OrientedPixels {
    std::vector<Eigen::Vector3f> positions;
    std::vector<Eigen::Vector3f> normals;
    std::vector<Eigen::Vector2f> image_positions;
  };

  static bool IsValidInput(const domain::frame::PinholeCamera& camera, const Eigen::MatrixXf& depth,
                           const Eigen::MatrixXf& kept_depth, float cell_size);
  static OrientedPixels CollectOrientedPixels(const domain::frame::PinholeCamera& camera,
                                              const Eigen::MatrixXf& depth,
                                              const Eigen::MatrixXf& kept_depth, float cell_size);
  static std::shared_ptr<domain::geometry::PointCloud> GeneratePointCloud(
      const domain::frame::RenderedImage& target, const OrientedPixels& pixels);
  static std::optional<Eigen::Vector3f> CalculateCameraNormal(
      const domain::frame::PinholeCamera& camera, const Eigen::MatrixXf& depth, Eigen::Index row,
      Eigen::Index column);
  static bool HasDepthAround(const Eigen::MatrixXf& depth, Eigen::Index row, Eigen::Index column);
  static Eigen::Vector3f CalculateCameraPoint(const domain::frame::PinholeCamera& camera,
                                              const Eigen::MatrixXf& depth, Eigen::Index row,
                                              Eigen::Index column);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_ORIENTED_POINT_CALCULATOR_WITH_DEPTH_BACK_PROJECTION_H_

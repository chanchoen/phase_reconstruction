#ifndef CORE_GEOMETRY_SAMPLING_SPARSE_POINT_CALCULATOR_WITH_DEPTH_BACK_PROJECTION_H_
#define CORE_GEOMETRY_SAMPLING_SPARSE_POINT_CALCULATOR_WITH_DEPTH_BACK_PROJECTION_H_

#include <memory>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/geometry/point_cloud.h"

namespace phase::core::geometry {

class SparsePointSamplingOptions {
 public:
  int points_per_view() const;
  void set_points_per_view(int points_per_view);
  float min_depth() const;
  void set_min_depth(float min_depth);
  float max_depth() const;
  void set_max_depth(float max_depth);

 private:
  int points_per_view_ = 3000;
  float min_depth_ = 0.1f;
  float max_depth_ = 6.0f;
};

class SparsePointCalculatorWithDepthBackProjection {
 public:
  static std::shared_ptr<domain::geometry::PointCloud> Run(
      const domain::frame::PinholeCamera& camera, const domain::frame::RenderedImage& target,
      const Eigen::MatrixXf& depth, const SparsePointSamplingOptions& options);

 private:
  static constexpr float kMaxAspectMismatch_ = 0.01f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_SPARSE_POINT_CALCULATOR_WITH_DEPTH_BACK_PROJECTION_H_

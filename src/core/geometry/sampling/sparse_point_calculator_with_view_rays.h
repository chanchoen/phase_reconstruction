#ifndef CORE_GEOMETRY_SAMPLING_SPARSE_POINT_CALCULATOR_WITH_VIEW_RAYS_H_
#define CORE_GEOMETRY_SAMPLING_SPARSE_POINT_CALCULATOR_WITH_VIEW_RAYS_H_

#include <cstdint>
#include <memory>

#include "core/geometry/sampling/sparse_point_calculator_with_depth_back_projection.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/geometry/point_cloud.h"

namespace phase::core::geometry {

class SparsePointCalculatorWithViewRays {
 public:
  static std::shared_ptr<domain::geometry::PointCloud> Run(
      const domain::frame::PinholeCamera& camera, const domain::frame::RenderedImage& target,
      std::uint32_t seed, const SparsePointSamplingOptions& options);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_SPARSE_POINT_CALCULATOR_WITH_VIEW_RAYS_H_

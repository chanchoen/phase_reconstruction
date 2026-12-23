#ifndef CORE_MODULE_RECONSTRUCTION_DEPTH_ESTIMATION_DEPTH_SURFACE_POINT_SET_CONVERTER_H_
#define CORE_MODULE_RECONSTRUCTION_DEPTH_ESTIMATION_DEPTH_SURFACE_POINT_SET_CONVERTER_H_

#include <memory>
#include <string>
#include <vector>

#include "core/module/reconstruction/depth_estimation/depth_surface_point_flow.h"
#include "domain/frame/point_set.h"

namespace phase::core::module {

class DepthSurfacePointSetConverter {
 public:
  static std::shared_ptr<const domain::frame::PointSet> Run(
      const DepthSurfacePoints& points, const std::vector<std::string>& view_image_names);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_DEPTH_ESTIMATION_DEPTH_SURFACE_POINT_SET_CONVERTER_H_

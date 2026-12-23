#include "core/module/reconstruction/depth_estimation/depth_surface_point_set_converter.h"

#include <utility>

#include "domain/frame/capture_set.h"

namespace phase::core::module {

std::shared_ptr<const domain::frame::PointSet> DepthSurfacePointSetConverter::Run(
    const DepthSurfacePoints& points, const std::vector<std::string>& view_image_names) {
  std::shared_ptr<domain::frame::CaptureSet> capture_set =
      std::make_shared<domain::frame::CaptureSet>();
  capture_set->SetCameras(points.cameras());
  if (view_image_names.size() == points.cameras().size()) {
    capture_set->set_image_names(view_image_names);
  }
  return std::make_shared<const domain::frame::PointSet>(points.point_cloud(), points.point_views(),
                                                         std::move(capture_set));
}

}  // namespace phase::core::module

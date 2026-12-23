#include "core/geometry/image/pinhole_camera_resolution_converter.h"

namespace phase::core::geometry {

std::optional<domain::frame::PinholeCamera> PinholeCameraResolutionConverter::Run(
    const domain::frame::PinholeCamera& camera, int width, int height) {
  if (!camera.IsValid() || width < 1 || height < 1) {
    return std::nullopt;
  }
  const double scale_x = static_cast<double>(width) / static_cast<double>(camera.width());
  const double scale_y = static_cast<double>(height) / static_cast<double>(camera.height());
  domain::frame::PinholeCamera rescaled = camera;
  rescaled.set_width(width);
  rescaled.set_height(height);
  rescaled.set_fx(static_cast<float>(static_cast<double>(camera.fx()) * scale_x));
  rescaled.set_cx(static_cast<float>(static_cast<double>(camera.cx()) * scale_x));
  rescaled.set_fy(static_cast<float>(static_cast<double>(camera.fy()) * scale_y));
  rescaled.set_cy(static_cast<float>(static_cast<double>(camera.cy()) * scale_y));
  return rescaled;
}

}  // namespace phase::core::geometry

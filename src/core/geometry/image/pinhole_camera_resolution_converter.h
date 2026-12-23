#ifndef CORE_GEOMETRY_IMAGE_PINHOLE_CAMERA_RESOLUTION_CONVERTER_H_
#define CORE_GEOMETRY_IMAGE_PINHOLE_CAMERA_RESOLUTION_CONVERTER_H_

#include <optional>

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class PinholeCameraResolutionConverter {
 public:
  static std::optional<domain::frame::PinholeCamera> Run(const domain::frame::PinholeCamera& camera,
                                                         int width, int height);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_PINHOLE_CAMERA_RESOLUTION_CONVERTER_H_

#ifndef CORE_GEOMETRY_IMAGE_RGB_IMAGE_UNDISTORTION_CALCULATOR_WITH_BILINEAR_H_
#define CORE_GEOMETRY_IMAGE_RGB_IMAGE_UNDISTORTION_CALCULATOR_WITH_BILINEAR_H_

#include <memory>

#include "core/geometry/image/undistortion_map_generator.h"
#include "domain/frame/rgb_image.h"

namespace phase::core::geometry {

class RgbImageUndistortionCalculatorWithBilinear {
 public:
  static std::shared_ptr<domain::frame::RgbImage> Run(const domain::frame::RgbImage& image,
                                                      const UndistortionMap& map,
                                                      int max_long_side);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_RGB_IMAGE_UNDISTORTION_CALCULATOR_WITH_BILINEAR_H_

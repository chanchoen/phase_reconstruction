#ifndef CORE_GEOMETRY_IMAGE_RENDERED_IMAGE_DOWNSAMPLE_CALCULATOR_WITH_AREA_AVERAGE_H_
#define CORE_GEOMETRY_IMAGE_RENDERED_IMAGE_DOWNSAMPLE_CALCULATOR_WITH_AREA_AVERAGE_H_

#include <memory>

#include "domain/frame/rendered_image.h"

namespace phase::core::geometry {

class RenderedImageDownsampleCalculatorWithAreaAverage {
 public:
  static std::shared_ptr<domain::frame::RenderedImage> Run(
      const domain::frame::RenderedImage& image, int max_long_side);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_RENDERED_IMAGE_DOWNSAMPLE_CALCULATOR_WITH_AREA_AVERAGE_H_

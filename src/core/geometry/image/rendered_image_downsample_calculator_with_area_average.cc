#include "core/geometry/image/rendered_image_downsample_calculator_with_area_average.h"

#include <utility>

#include "core/geometry/image/image_downsample_calculator_with_area_average.h"

namespace phase::core::geometry {

std::shared_ptr<domain::frame::RenderedImage> RenderedImageDownsampleCalculatorWithAreaAverage::Run(
    const domain::frame::RenderedImage& image, int max_long_side) {
  if (!image.IsValid() || image.red().size() == 0) {
    return nullptr;
  }
  const std::shared_ptr<Eigen::MatrixXf> red =
      ImageDownsampleCalculatorWithAreaAverage::Run(image.red(), max_long_side);
  const std::shared_ptr<Eigen::MatrixXf> green =
      ImageDownsampleCalculatorWithAreaAverage::Run(image.green(), max_long_side);
  const std::shared_ptr<Eigen::MatrixXf> blue =
      ImageDownsampleCalculatorWithAreaAverage::Run(image.blue(), max_long_side);
  if (red == nullptr || green == nullptr || blue == nullptr) {
    return nullptr;
  }
  std::shared_ptr<domain::frame::RenderedImage> result =
      std::make_shared<domain::frame::RenderedImage>();
  result->red() = std::move(*red);
  result->green() = std::move(*green);
  result->blue() = std::move(*blue);
  if (image.alpha().size() > 0) {
    const std::shared_ptr<Eigen::MatrixXf> alpha =
        ImageDownsampleCalculatorWithAreaAverage::Run(image.alpha(), max_long_side);
    if (alpha == nullptr) {
      return nullptr;
    }
    result->alpha() = std::move(*alpha);
  }
  return result;
}

}  // namespace phase::core::geometry

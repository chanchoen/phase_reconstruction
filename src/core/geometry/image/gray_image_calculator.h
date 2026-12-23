#ifndef CORE_GEOMETRY_IMAGE_GRAY_IMAGE_CALCULATOR_H_
#define CORE_GEOMETRY_IMAGE_GRAY_IMAGE_CALCULATOR_H_

#include <vector>

#include "domain/frame/rgb_image.h"

namespace phase::core::geometry {

class GrayImageCalculator {
 public:
  static std::vector<float> Run(const domain::frame::RgbImage& image);

 private:
  static constexpr float kRedWeight_ = 0.299f;
  static constexpr float kGreenWeight_ = 0.587f;
  static constexpr float kBlueWeight_ = 0.114f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_GRAY_IMAGE_CALCULATOR_H_

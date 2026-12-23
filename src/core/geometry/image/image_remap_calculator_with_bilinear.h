#ifndef CORE_GEOMETRY_IMAGE_IMAGE_REMAP_CALCULATOR_WITH_BILINEAR_H_
#define CORE_GEOMETRY_IMAGE_IMAGE_REMAP_CALCULATOR_WITH_BILINEAR_H_

#include <cstdint>
#include <memory>

#include "core/geometry/image/undistortion_map_generator.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"

namespace phase::core::geometry {

class ImageRemapCalculatorWithBilinear {
 public:
  static std::shared_ptr<domain::frame::RenderedImage> Run(const domain::frame::RgbImage& source,
                                                           const UndistortionMap& map);

 private:
  static constexpr float kMaxCodeValue_ = domain::frame::RgbImage::kMaxCodeValue_;
  static constexpr float kMinSourceCoordinate_ = -1.0f;

  static bool IsValidInput(const domain::frame::RgbImage& source, const UndistortionMap& map);
  static std::shared_ptr<domain::frame::RenderedImage> CreateImage(int width, int height);
  static float ClampSourceCoordinate(float value, int size);
  static void ApplySample(const std::uint8_t* pixels, int width, int height, float x, float y,
                          int row, int column, Eigen::MatrixXf* const* channels);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_IMAGE_REMAP_CALCULATOR_WITH_BILINEAR_H_

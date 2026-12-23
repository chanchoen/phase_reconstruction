#ifndef CORE_GEOMETRY_IMAGE_RGB_IMAGE_DOWNSAMPLE_CALCULATOR_WITH_AREA_AVERAGE_H_
#define CORE_GEOMETRY_IMAGE_RGB_IMAGE_DOWNSAMPLE_CALCULATOR_WITH_AREA_AVERAGE_H_

#include <cstddef>
#include <memory>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/rgb_image.h"

namespace phase::core::geometry {

class RgbImageDownsampleCalculatorWithAreaAverage {
 public:
  static std::shared_ptr<const domain::frame::RgbImage> Run(
      std::shared_ptr<const domain::frame::RgbImage> image, int max_long_side);

 private:
  static Eigen::MatrixXf ChannelOf(const domain::frame::RgbImage& image, std::size_t channel);
  static void WriteChannel(const Eigen::MatrixXf& values, std::size_t channel,
                           domain::frame::RgbImage* image);
  static std::size_t PixelIndex(int width, int row, int column);

  static constexpr std::size_t kChannelCount_ = domain::frame::RgbImage::kChannelCount_;
  static constexpr float kMaxCodeValue_ = domain::frame::RgbImage::kMaxCodeValue_;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_RGB_IMAGE_DOWNSAMPLE_CALCULATOR_WITH_AREA_AVERAGE_H_

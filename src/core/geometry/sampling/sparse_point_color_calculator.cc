#include "core/geometry/sampling/sparse_point_color_calculator.h"
#include "domain/frame/rgb_image.h"

#include <algorithm>
#include <cmath>

namespace phase::core::geometry {

Eigen::Matrix<std::uint8_t, 1, 3> SparsePointColorCalculator::Run(
    const domain::frame::RenderedImage& target, const Eigen::Vector2f& normalized_position) {
  const Eigen::MatrixXf& red = target.red();
  const Eigen::Index width = red.cols();
  const Eigen::Index height = red.rows();
  Eigen::Matrix<std::uint8_t, 1, 3> color;
  color.setZero();
  if (width == 0 || height == 0) {
    return color;
  }
  const Eigen::Index x = std::clamp<Eigen::Index>(
      static_cast<Eigen::Index>(std::floor(normalized_position.x() * static_cast<float>(width))), 0,
      width - 1);
  const Eigen::Index y = std::clamp<Eigen::Index>(
      static_cast<Eigen::Index>(std::floor(normalized_position.y() * static_cast<float>(height))),
      0, height - 1);
  const Eigen::MatrixXf* channels[] = {&red, &target.green(), &target.blue()};
  for (int channel = 0; channel < 3; ++channel) {
    const float value = std::clamp((*channels[channel])(y, x), 0.0f, 1.0f);
    color(channel) =
        static_cast<std::uint8_t>(std::lround(value * domain::frame::RgbImage::kMaxCodeValue_));
  }
  return color;
}

}  // namespace phase::core::geometry

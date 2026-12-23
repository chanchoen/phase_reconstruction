#include "core/geometry/splatting/gaussian_screen_extent_calculator.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace phase::core::geometry {

domain::splat::GaussianScreenExtent GaussianScreenExtentCalculator::Run(
    const Eigen::Vector2f& mean_pixel, float radius_pixels, int image_width, int image_height,
    int tile_size) {
  if (tile_size <= 0) {
    throw std::invalid_argument("Tile size must be positive.");
  }
  domain::splat::GaussianScreenExtent extent;
  if (image_width <= 0 || image_height <= 0 || !mean_pixel.allFinite() ||
      !std::isfinite(radius_pixels) || !(radius_pixels > 0.0f)) {
    return extent;
  }

  Eigen::Vector2i& pixel_min = extent.pixel_min();
  Eigen::Vector2i& pixel_max = extent.pixel_max();
  pixel_min =
      Eigen::Vector2i(ClampToImage(std::floor(mean_pixel.x() - radius_pixels), image_width),
                      ClampToImage(std::floor(mean_pixel.y() - radius_pixels), image_height));
  pixel_max =
      Eigen::Vector2i(ClampToImage(std::ceil(mean_pixel.x() + radius_pixels), image_width),
                      ClampToImage(std::ceil(mean_pixel.y() + radius_pixels), image_height));
  extent.set_is_visible(pixel_max.x() > pixel_min.x() && pixel_max.y() > pixel_min.y());
  if (!extent.is_visible()) {
    pixel_max = pixel_min;
    return extent;
  }

  extent.tile_min() = pixel_min / tile_size;
  extent.tile_max() = (pixel_max + Eigen::Vector2i::Constant(tile_size - 1)) / tile_size;
  return extent;
}

int GaussianScreenExtentCalculator::ClampToImage(float bound, int image_extent) {
  return static_cast<int>(std::min(std::max(bound, 0.0f), static_cast<float>(image_extent)));
}

}  // namespace phase::core::geometry

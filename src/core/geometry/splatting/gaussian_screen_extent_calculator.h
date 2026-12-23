#ifndef CORE_GEOMETRY_SPLATTING_GAUSSIAN_SCREEN_EXTENT_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_GAUSSIAN_SCREEN_EXTENT_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/projected_splat.h"

namespace phase::core::geometry {

class GaussianScreenExtentCalculator {
 public:
  static constexpr int kDefaultTileSize_ = 16;

  static domain::splat::GaussianScreenExtent Run(const Eigen::Vector2f& mean_pixel,
                                                 float radius_pixels, int image_width,
                                                 int image_height,
                                                 int tile_size = kDefaultTileSize_);

 private:
  static int ClampToImage(float bound, int image_extent);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_GAUSSIAN_SCREEN_EXTENT_CALCULATOR_H_

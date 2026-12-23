#include "infrastructure/splat/preparation/splat_tile_contribution_calculator.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace phase::infrastructure::splat {

bool SplatTileContributionCalculator::Run(const GpuSplat& splat, int tile_x, int tile_y,
                                          int tile_size, float min_alpha) {
  const float lower = LoweredExponent(splat, tile_x, tile_y, tile_size);
  if (lower < 0.0f) {
    return false;
  }
  const float reached_alpha = splat.opacity * std::exp(-0.5f * lower);
  return !(reached_alpha < kAlphaMargin_ * min_alpha);
}

bool SplatTileContributionCalculator::CanContribute(const GpuSplat& splat, float min_alpha) {
  return !(splat.opacity < kAlphaMargin_ * min_alpha);
}

float SplatTileContributionCalculator::ExponentLimit(const GpuSplat& splat, float min_alpha) {
  const float limit = 2.0f * std::log(splat.opacity / (kAlphaMargin_ * min_alpha));
  return limit * (1.0f + kLimitSlack_) + kLimitSlack_;
}

bool SplatTileContributionCalculator::IsWithinLimit(const GpuSplat& splat, int tile_x, int tile_y,
                                                    int tile_size, float exponent_limit) {
  const float lower = LoweredExponent(splat, tile_x, tile_y, tile_size);
  return lower >= 0.0f && lower <= exponent_limit;
}

float SplatTileContributionCalculator::LoweredExponent(const GpuSplat& splat, int tile_x,
                                                       int tile_y, int tile_size) {
  const int pixel_x0 = std::max(tile_x * tile_size, splat.pixel_min_x);
  const int pixel_x1 = std::min((tile_x + 1) * tile_size, splat.pixel_max_x);
  const int pixel_y0 = std::max(tile_y * tile_size, splat.pixel_min_y);
  const int pixel_y1 = std::min((tile_y + 1) * tile_size, splat.pixel_max_y);
  if (pixel_x0 >= pixel_x1 || pixel_y0 >= pixel_y1) {
    return -1.0f;
  }
  const float x0 = static_cast<float>(pixel_x0) + 0.5f - splat.mean_x;
  const float x1 = static_cast<float>(pixel_x1 - 1) + 0.5f - splat.mean_x;
  const float y0 = static_cast<float>(pixel_y0) + 0.5f - splat.mean_y;
  const float y1 = static_cast<float>(pixel_y1 - 1) + 0.5f - splat.mean_y;
  const float minimum = MinimumOverBox(splat.conic_a, splat.conic_b, splat.conic_c, x0, x1, y0, y1);
  const float reach_x = std::max(std::abs(x0), std::abs(x1));
  const float reach_y = std::max(std::abs(y0), std::abs(y1));
  const float magnitude = std::abs(splat.conic_a) * reach_x * reach_x +
                          2.0f * std::abs(splat.conic_b) * reach_x * reach_y +
                          std::abs(splat.conic_c) * reach_y * reach_y;
  return std::max(minimum - kFormMargin_ * magnitude - kFormMargin_, 0.0f);
}

float SplatTileContributionCalculator::MinimumOverBox(float a, float b, float c, float x0, float x1,
                                                      float y0, float y1) {
  if (x0 <= 0.0f && 0.0f <= x1 && y0 <= 0.0f && 0.0f <= y1) {
    return 0.0f;
  }
  float minimum = std::numeric_limits<float>::infinity();
  const float xs[2] = {x0, x1};
  const float ys[2] = {y0, y1};
  for (int edge = 0; edge < 2; ++edge) {
    const float x = xs[edge];
    const float y = std::clamp(-b * x / c, y0, y1);
    minimum = std::min(minimum, a * x * x + 2.0f * b * x * y + c * y * y);
    const float y_edge = ys[edge];
    const float x_on_edge = std::clamp(-b * y_edge / a, x0, x1);
    minimum = std::min(
        minimum, a * x_on_edge * x_on_edge + 2.0f * b * x_on_edge * y_edge + c * y_edge * y_edge);
  }
  return minimum;
}

}  // namespace phase::infrastructure::splat

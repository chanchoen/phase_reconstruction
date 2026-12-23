#include "test_support/cpu_reference/splat_pixel_alpha_calculator.h"

#include <cmath>

namespace phase::core::geometry {

SplatPixelAlpha SplatPixelAlphaCalculator::Run(const domain::splat::ProjectedSplat& splat,
                                               const Eigen::Vector2f& pixel_center,
                                               const domain::splat::RenderSettings& settings) {
  const Eigen::Vector2f offset = pixel_center - splat.mean_pixel();
  const Eigen::Vector3f& conic = splat.conic();
  return AtOffset(conic.x(), conic.y(), conic.z(), splat.opacity(), offset.x(), offset.y(),
                  settings.min_alpha(), settings.max_alpha());
}

SplatPixelAlpha SplatPixelAlphaCalculator::AtOffset(float conic_a, float conic_b, float conic_c,
                                                    float opacity, float dx, float dy,
                                                    float min_alpha, float max_alpha) {
  SplatPixelAlpha result;
  result.offset = Eigen::Vector2f(dx, dy);
  const float exponent = conic_a * dx * dx + 2.0f * conic_b * dx * dy + conic_c * dy * dy;
  result.falloff = std::exp(-0.5f * exponent);
  const float unclamped_alpha = opacity * result.falloff;
  result.is_clamped = unclamped_alpha > max_alpha;
  result.alpha = result.is_clamped ? max_alpha : unclamped_alpha;
  result.is_contributing = result.alpha >= min_alpha;
  return result;
}

}  // namespace phase::core::geometry

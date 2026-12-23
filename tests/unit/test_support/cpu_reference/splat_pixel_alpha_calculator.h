#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PIXEL_ALPHA_CALCULATOR_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PIXEL_ALPHA_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"

namespace phase::core::geometry {

struct SplatPixelAlpha {
  Eigen::Vector2f offset = Eigen::Vector2f::Zero();
  float falloff = 0.0f;
  float alpha = 0.0f;
  bool is_clamped = false;
  bool is_contributing = false;
};

class SplatPixelAlphaCalculator {
 public:
  static SplatPixelAlpha Run(const domain::splat::ProjectedSplat& splat,
                             const Eigen::Vector2f& pixel_center,
                             const domain::splat::RenderSettings& settings);

  static SplatPixelAlpha AtOffset(float conic_a, float conic_b, float conic_c, float opacity,
                                  float dx, float dy, float min_alpha, float max_alpha);
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PIXEL_ALPHA_CALCULATOR_H_

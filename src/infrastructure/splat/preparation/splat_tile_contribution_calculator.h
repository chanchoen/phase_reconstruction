#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_CONTRIBUTION_CALCULATOR_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_CONTRIBUTION_CALCULATOR_H_

#include "infrastructure/splat/preparation/splat_gpu_types.h"

namespace phase::infrastructure::splat {

class SplatTileContributionCalculator {
 public:
  static constexpr float kAlphaMargin_ = 0.999f;
  static constexpr float kFormMargin_ = 1e-4f;

  static bool Run(const GpuSplat& splat, int tile_x, int tile_y, int tile_size, float min_alpha);
  static bool CanContribute(const GpuSplat& splat, float min_alpha);

  static float ExponentLimit(const GpuSplat& splat, float min_alpha);
  static bool IsWithinLimit(const GpuSplat& splat, int tile_x, int tile_y, int tile_size,
                            float exponent_limit);

 private:
  static float LoweredExponent(const GpuSplat& splat, int tile_x, int tile_y, int tile_size);
  static float MinimumOverBox(float a, float b, float c, float x0, float x1, float y0, float y1);
  static constexpr float kLimitSlack_ = 1e-5f;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_CONTRIBUTION_CALCULATOR_H_

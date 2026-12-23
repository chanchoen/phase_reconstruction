#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_LIST_CALCULATOR_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_LIST_CALCULATOR_H_

#include <cstddef>

#include "infrastructure/splat/preparation/splat_gpu_types.h"

namespace phase::infrastructure::splat {

class SplatTileListCalculator {
 public:
  static constexpr std::size_t kSplatsPerBlock_ = 256;

  static SplatTileLists Run(const SplatCompositingInput& input, int image_width, int image_height);
  static SplatTileLists Run(const SplatCompositingInput& input, int image_width, int image_height,
                            float min_alpha);
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_LIST_CALCULATOR_H_

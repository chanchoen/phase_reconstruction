#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_SPLAT_RASTERIZER_MEMORY_RELEASER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_SPLAT_RASTERIZER_MEMORY_RELEASER_H_

#include "core/ports/reconstruction/splat_training_rasterizer.h"

namespace phase::core::module {

class SplatRasterizerMemoryReleaser {
 public:
  static void Run(ports::SplatTrainingRasterizer& rasterizer);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_SPLAT_RASTERIZER_MEMORY_RELEASER_H_

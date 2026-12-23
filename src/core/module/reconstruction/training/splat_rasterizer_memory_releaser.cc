#include "core/module/reconstruction/training/splat_rasterizer_memory_releaser.h"

namespace phase::core::module {

void SplatRasterizerMemoryReleaser::Run(ports::SplatTrainingRasterizer& rasterizer) {
  try {
    rasterizer.BindResidentParameters(nullptr);
    rasterizer.ReleaseCachedMemory();
  } catch (...) {}
}

}  // namespace phase::core::module

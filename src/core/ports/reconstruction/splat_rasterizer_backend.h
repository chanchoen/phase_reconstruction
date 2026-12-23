#ifndef CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_BACKEND_H_
#define CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_BACKEND_H_

#include "core/ports/reconstruction/splat_contribution_rasterizer.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"

namespace phase::core::ports {

class SplatRasterizerBackend : public SplatTrainingRasterizer, public SplatContributionRasterizer {
 protected:
  SplatRasterizerBackend() = default;
  SplatRasterizerBackend(const SplatRasterizerBackend&) = default;
  SplatRasterizerBackend& operator=(const SplatRasterizerBackend&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_BACKEND_H_

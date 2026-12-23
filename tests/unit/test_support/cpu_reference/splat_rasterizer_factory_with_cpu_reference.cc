#include "test_support/cpu_reference/splat_rasterizer_factory_with_cpu_reference.h"

#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"

namespace phase::infrastructure::rendering {

std::shared_ptr<core::ports::SplatRasterizerBackend>
SplatRasterizerFactoryWithCpuReference::Create() {
  return std::make_shared<SplatRasterizerWithCpuReference>();
}

}  // namespace phase::infrastructure::rendering

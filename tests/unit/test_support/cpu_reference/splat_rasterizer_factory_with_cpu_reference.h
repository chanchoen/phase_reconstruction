#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_RASTERIZER_FACTORY_WITH_CPU_REFERENCE_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_RASTERIZER_FACTORY_WITH_CPU_REFERENCE_H_

#include <memory>

#include "core/ports/reconstruction/splat_rasterizer_backend.h"
#include "core/ports/reconstruction/splat_rasterizer_factory.h"

namespace phase::infrastructure::rendering {

class SplatRasterizerFactoryWithCpuReference final : public core::ports::SplatRasterizerFactory {
 public:
  std::shared_ptr<core::ports::SplatRasterizerBackend> Create() override;
};

}  // namespace phase::infrastructure::rendering

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_RASTERIZER_FACTORY_WITH_CPU_REFERENCE_H_

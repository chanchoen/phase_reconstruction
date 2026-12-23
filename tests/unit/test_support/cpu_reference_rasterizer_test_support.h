#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_RASTERIZER_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_RASTERIZER_TEST_SUPPORT_H_

#include <memory>

#include "core/ports/reconstruction/splat_rasterizer_backend.h"
#include "core/ports/reconstruction/splat_rasterizer_factory.h"
#include "test_support/cpu_reference/splat_rasterizer_factory_with_cpu_reference.h"
#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"

namespace phase::test_support {

using SplatRasterizerWithCpuReference = infrastructure::rendering::SplatRasterizerWithCpuReference;

inline std::shared_ptr<core::ports::SplatRasterizerBackend> MakeCpuReferenceRasterizer() {
  return std::make_shared<SplatRasterizerWithCpuReference>();
}

inline std::shared_ptr<core::ports::SplatRasterizerFactory> MakeCpuReferenceRasterizerFactory() {
  return std::make_shared<infrastructure::rendering::SplatRasterizerFactoryWithCpuReference>();
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_RASTERIZER_TEST_SUPPORT_H_

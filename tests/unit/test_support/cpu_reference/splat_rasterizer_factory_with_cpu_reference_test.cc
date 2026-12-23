#include "test_support/cpu_reference/splat_rasterizer_factory_with_cpu_reference.h"

#include <gtest/gtest.h>

#include <memory>

namespace phase::infrastructure::rendering {

TEST(SplatRasterizerFactoryWithCpuReferenceTest, AlwaysHandsOutTheCpuReference) {
  SplatRasterizerFactoryWithCpuReference factory;
  core::ports::SplatRasterizerFactory& port = factory;
  const std::shared_ptr<core::ports::SplatRasterizerBackend> rasterizer = port.Create();
  ASSERT_NE(rasterizer, nullptr);
  EXPECT_EQ(rasterizer->backend_name(), "cpu");
}

}  // namespace phase::infrastructure::rendering

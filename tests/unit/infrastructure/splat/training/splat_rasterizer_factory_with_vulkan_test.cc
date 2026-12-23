#include "infrastructure/splat/training/splat_rasterizer_factory_with_vulkan.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <thread>
#include <vector>

#include "core/ports/reconstruction/splat_rasterizer_backend.h"
#include "infrastructure/splat/training/splat_rasterizer_with_vulkan.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {

TEST(SplatRasterizerFactoryWithVulkan, HandsOutOneSharedVulkanRasterizer) {
  if (vulkan::test_support::SharedVulkanRenderDevice() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatRasterizerFactoryWithVulkan factory;
  const std::shared_ptr<core::ports::SplatRasterizerBackend> first = factory.Create();
  ASSERT_NE(first, nullptr);
  EXPECT_EQ(first, factory.Create());
  EXPECT_EQ(first->backend_name(), "vulkan");
  EXPECT_NE(std::dynamic_pointer_cast<SplatRasterizerWithVulkan>(first), nullptr);
}

TEST(SplatRasterizerFactoryWithVulkan, ConcurrentCallersShareOneRasterizer) {
  if (vulkan::test_support::SharedVulkanRenderDevice() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatRasterizerFactoryWithVulkan factory;
  std::vector<std::shared_ptr<core::ports::SplatRasterizerBackend>> created(4);
  std::vector<std::thread> threads;
  for (std::size_t index = 0; index < created.size(); ++index) {
    threads.emplace_back([&factory, &created, index] { created[index] = factory.Create(); });
  }
  for (std::thread& thread : threads) {
    thread.join();
  }
  ASSERT_NE(created[0], nullptr);
  for (const std::shared_ptr<core::ports::SplatRasterizerBackend>& rasterizer : created) {
    EXPECT_EQ(rasterizer, created[0]);
  }
}

TEST(SplatRasterizerFactoryWithVulkan, HandsOutNothingWithoutVulkan) {
  if (vulkan::test_support::SharedVulkanRenderDevice() != nullptr) {
    GTEST_SKIP() << "Vulkan is available on this host";
  }
  SplatRasterizerFactoryWithVulkan factory;
  EXPECT_EQ(factory.Create(), nullptr);
  EXPECT_EQ(factory.Create(), nullptr);
}

}  // namespace phase::infrastructure::splat

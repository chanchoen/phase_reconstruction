#include "infrastructure/vulkan/render_graph/vulkan_render_graph.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <vector>

#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_image.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanPassGraphTest, OrdersATransferChainAndReadsTheResultBack) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanDeviceFunctions& functions = device->handles().functions();
  constexpr VkDeviceSize kBytes = 256;
  const VulkanBuffer source(device->allocator(), kBytes,
                            VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                            VulkanMemoryKind::kDeviceLocal);
  VulkanBuffer readback(device->allocator(), kBytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                        VulkanMemoryKind::kHostReadback);
  VulkanFrameRing ring(device->queue(), 1);
  const VkCommandBuffer command_buffer = ring.Begin();
  VulkanRenderGraph graph(device->handles());
  const VulkanRenderGraphResourceId from = graph.ImportBuffer(source.buffer());
  const VulkanRenderGraphResourceId to = graph.ImportBuffer(readback.buffer());
  graph.AddPass("fill", {{from, VulkanResourceAccess::kTransferWrite}},
                [&](VkCommandBuffer recording) {
                  functions.vkCmdFillBuffer(recording, source.buffer(), 0, kBytes, 0x01020304u);
                });
  graph.AddPass(
      "copy",
      {{from, VulkanResourceAccess::kTransferRead}, {to, VulkanResourceAccess::kTransferWrite}},
      [&](VkCommandBuffer recording) {
        const VkBufferCopy region{0, 0, kBytes};
        functions.vkCmdCopyBuffer(recording, source.buffer(), readback.buffer(), 1, &region);
      });
  graph.Transition(to, VulkanResourceAccess::kHostRead);
  EXPECT_EQ(graph.pass_count(), 3u);
  graph.Execute(command_buffer);
  EXPECT_EQ(graph.pass_count(), 0u);
  EXPECT_GE(graph.emitted_barrier_count(), 4u);
  ring.SubmitAndWait();
  std::vector<std::uint32_t> words(kBytes / sizeof(std::uint32_t));
  readback.Read(words.data(), kBytes);
  for (auto word : words) {
    ASSERT_EQ(word, 0x01020304u);
  }
  EXPECT_THROW(graph.AddPass("unknown", {{99, VulkanResourceAccess::kTransferRead}}, nullptr),
               std::out_of_range);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanPassGraphTest, TransitionsImageLayoutsBetweenPasses) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanDeviceFunctions& functions = device->handles().functions();
  const VulkanImage image(device->allocator(),
                          {4, 2, VK_FORMAT_R32_SFLOAT,
                           VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT});
  VulkanBuffer readback(device->allocator(), 4 * 2 * sizeof(float),
                        VK_BUFFER_USAGE_TRANSFER_DST_BIT, VulkanMemoryKind::kHostReadback);
  VulkanFrameRing ring(device->queue(), 1);
  const VkCommandBuffer command_buffer = ring.Begin();
  VulkanRenderGraph graph(device->handles());
  const VulkanRenderGraphResourceId target =
      graph.ImportImage(image.image(), VK_IMAGE_ASPECT_COLOR_BIT);
  const VulkanRenderGraphResourceId destination = graph.ImportBuffer(readback.buffer());
  graph.AddPass(
      "clear", {{target, VulkanResourceAccess::kTransferWrite}}, [&](VkCommandBuffer recording) {
        const VkClearColorValue color{{0.25f, 0.0f, 0.0f, 0.0f}};
        const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        functions.vkCmdClearColorImage(recording, image.image(),
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &color, 1, &range);
      });
  graph.AddPass("copy",
                {{target, VulkanResourceAccess::kTransferRead},
                 {destination, VulkanResourceAccess::kTransferWrite}},
                [&](VkCommandBuffer recording) {
                  VkBufferImageCopy region{};
                  region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                  region.imageExtent = {4, 2, 1};
                  functions.vkCmdCopyImageToBuffer(recording, image.image(),
                                                   VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                                   readback.buffer(), 1, &region);
                });
  graph.Transition(destination, VulkanResourceAccess::kHostRead);
  graph.Execute(command_buffer);
  ring.SubmitAndWait();
  std::vector<float> texels(8);
  readback.Read(texels.data(), texels.size() * sizeof(float));
  EXPECT_EQ(texels, std::vector<float>(8, 0.25f));
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::vulkan

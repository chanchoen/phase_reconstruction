#include "infrastructure/vulkan/pipeline/vulkan_descriptor_writer.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_kernels.h"
#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/pipeline/vulkan_compute_pipeline.h"
#include "infrastructure/vulkan/render_graph/vulkan_render_graph.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanDescriptorWriter, RejectsDescriptorsThatDifferFromTheLayout) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanPipelineLayout layout(
      device->handles(), {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE},
                          VK_SHADER_STAGE_COMPUTE_BIT,
                          0});
  const VulkanBuffer buffer(device->allocator(), 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                            VulkanMemoryKind::kDeviceLocal);
  VulkanDescriptorWriter writer(layout);
  EXPECT_THROW(writer.Buffer(0, VK_NULL_HANDLE), std::invalid_argument);
  EXPECT_THROW(writer.StorageImage(0, VK_NULL_HANDLE), std::invalid_argument);
  EXPECT_THROW(writer.Buffer(1, buffer), std::invalid_argument);
  EXPECT_THROW(writer.Buffer(4, buffer), std::out_of_range);

  VulkanDescriptorWriter incomplete(layout);
  incomplete.Buffer(0, buffer);
  EXPECT_THROW(incomplete.Push(VK_NULL_HANDLE, VK_PIPELINE_BIND_POINT_COMPUTE),
               std::invalid_argument);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanDescriptorWriter, PushesTheBuffersAComputeDispatchReads) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  constexpr std::uint32_t kCount = 300;
  const VulkanPipelineLayout layout(
      device->handles(), {std::vector<VkDescriptorType>(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
                          VK_SHADER_STAGE_COMPUTE_BIT,
                          sizeof(splat::VulkanScanParameters),
                          {0, 2, 3}});
  const VulkanComputePipeline pipeline(layout, splat::SplatPreparationKernels::ScanBlocks(), {},
                                       device->pipeline_cache());
  VulkanBuffer values(device->allocator(), kCount * sizeof(std::uint32_t),
                      VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VulkanMemoryKind::kHostUpload);
  const VulkanBuffer sums(device->allocator(), kCount * sizeof(std::uint32_t),
                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VulkanMemoryKind::kHostReadback);
  const std::vector<std::uint32_t> input(kCount, 2u);
  values.Write(input.data(), input.size() * sizeof(std::uint32_t));
  const splat::VulkanScanParameters parameters{kCount, 0};

  VulkanFrameRing frames(device->queue(), 1);
  const VkCommandBuffer recording = frames.Begin();
  VulkanRenderGraph graph(device->handles());
  const VulkanRenderGraphResourceId input_resource = graph.ImportBuffer(values.buffer());
  const VulkanRenderGraphResourceId output_resource = graph.ImportBuffer(sums.buffer());
  graph.AddPass("test.scan",
                {{input_resource, VulkanResourceAccess::kComputeRead},
                 {output_resource, VulkanResourceAccess::kComputeWrite}},
                [&layout, &pipeline, &values, &sums, &parameters](VkCommandBuffer command_buffer) {
                  pipeline.Bind(command_buffer);
                  VulkanDescriptorWriter(layout)
                      .Buffer(0, values)
                      .Buffer(2, values.buffer())
                      .Buffer(3, sums)
                      .Push(command_buffer, VK_PIPELINE_BIND_POINT_COMPUTE);
                  layout.PushConstants(command_buffer, &parameters, sizeof(parameters));
                  pipeline.Dispatch(command_buffer, 1);
                });
  graph.Transition(output_resource, VulkanResourceAccess::kHostRead);
  graph.Execute(recording);
  frames.SubmitAndWait();

  std::vector<std::uint32_t> result(kCount);
  sums.Read(result.data(), result.size() * sizeof(std::uint32_t));
  for (std::uint32_t index = 0; index < kCount; ++index) {
    ASSERT_EQ(result[index], 2u * index) << index;
  }
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::vulkan

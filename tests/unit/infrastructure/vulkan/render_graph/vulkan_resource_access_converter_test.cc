#include "infrastructure/vulkan/render_graph/vulkan_resource_access_converter.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::vulkan {

static bool HasWriteAccess(VkAccessFlags2 access) {
  constexpr VkAccessFlags2 kWriteAccess =
      VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT |
      VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT |
      VK_ACCESS_2_HOST_WRITE_BIT;
  return (access & kWriteAccess) != 0;
}

TEST(VulkanResourceAccessConverter, NoAccessWaitsOnNothing) {
  const VulkanAccessScope scope = VulkanResourceAccessConverter::Run(VulkanResourceAccess::kNone);
  EXPECT_EQ(scope.stages(), VK_PIPELINE_STAGE_2_NONE);
  EXPECT_EQ(scope.access(), VK_ACCESS_2_NONE);
  EXPECT_EQ(scope.layout(), VK_IMAGE_LAYOUT_UNDEFINED);
  EXPECT_FALSE(scope.writes());
}

TEST(VulkanResourceAccessConverter, ComputeStorageAccessesUseTheGeneralLayout) {
  const VulkanAccessScope read =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kComputeRead);
  EXPECT_EQ(read.stages(), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
  EXPECT_EQ(read.access(), VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
  EXPECT_EQ(read.layout(), VK_IMAGE_LAYOUT_GENERAL);
  EXPECT_FALSE(read.writes());

  const VulkanAccessScope write =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kComputeWrite);
  EXPECT_EQ(write.access(), VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
  EXPECT_EQ(write.layout(), VK_IMAGE_LAYOUT_GENERAL);
  EXPECT_TRUE(write.writes());

  const VulkanAccessScope read_write =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kComputeReadWrite);
  EXPECT_EQ(read_write.access(),
            VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
  EXPECT_TRUE(read_write.writes());
}

TEST(VulkanResourceAccessConverter, SampledReadsUseTheShaderReadOnlyLayout) {
  const VulkanAccessScope compute =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kComputeSampled);
  EXPECT_EQ(compute.stages(), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
  EXPECT_EQ(compute.access(), VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
  EXPECT_EQ(compute.layout(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

  const VulkanAccessScope fragment =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kFragmentSampled);
  EXPECT_EQ(fragment.stages(), VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
  EXPECT_EQ(fragment.layout(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

  const VulkanAccessScope depth =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kDepthSampled);
  EXPECT_EQ(depth.stages(),
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
  EXPECT_EQ(depth.layout(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
  EXPECT_FALSE(depth.writes());
}

TEST(VulkanResourceAccessConverter, GraphicsInputsReadTheirFixedFunctionStages) {
  EXPECT_EQ(VulkanResourceAccessConverter::Run(VulkanResourceAccess::kIndirectRead).stages(),
            VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT);
  EXPECT_EQ(VulkanResourceAccessConverter::Run(VulkanResourceAccess::kVertexRead).access(),
            VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT);
  EXPECT_EQ(VulkanResourceAccessConverter::Run(VulkanResourceAccess::kIndexRead).stages(),
            VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT);
  const VulkanAccessScope shader_read =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kGraphicsShaderRead);
  EXPECT_EQ(shader_read.stages(),
            VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
  EXPECT_EQ(shader_read.access(), VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
}

TEST(VulkanResourceAccessConverter, AttachmentsUseTheirAttachmentLayouts) {
  const VulkanAccessScope color =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kColorAttachmentReadWrite);
  EXPECT_EQ(color.stages(), VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);
  EXPECT_EQ(color.access(),
            VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
  EXPECT_EQ(color.layout(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
  EXPECT_TRUE(color.writes());

  const VulkanAccessScope depth =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kDepthAttachmentWrite);
  EXPECT_EQ(depth.stages(), VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
                                VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT);
  EXPECT_EQ(depth.access(), VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
  EXPECT_EQ(depth.layout(), VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
  EXPECT_TRUE(depth.writes());
}

TEST(VulkanResourceAccessConverter, TransfersHostAccessAndPresentationUseTheirLayouts) {
  EXPECT_EQ(VulkanResourceAccessConverter::Run(VulkanResourceAccess::kTransferRead).layout(),
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
  EXPECT_EQ(VulkanResourceAccessConverter::Run(VulkanResourceAccess::kTransferWrite).layout(),
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
  const VulkanAccessScope host_read =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kHostRead);
  EXPECT_EQ(host_read.stages(), VK_PIPELINE_STAGE_2_HOST_BIT);
  EXPECT_EQ(host_read.access(), VK_ACCESS_2_HOST_READ_BIT);
  EXPECT_EQ(host_read.layout(), VK_IMAGE_LAYOUT_GENERAL);
  EXPECT_TRUE(VulkanResourceAccessConverter::Run(VulkanResourceAccess::kHostWrite).writes());

  const VulkanAccessScope release =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kExternalRelease);
  EXPECT_EQ(release.stages(), VK_PIPELINE_STAGE_2_NONE);
  EXPECT_EQ(release.layout(), VK_IMAGE_LAYOUT_GENERAL);
  const VulkanAccessScope present =
      VulkanResourceAccessConverter::Run(VulkanResourceAccess::kPresent);
  EXPECT_EQ(present.stages(), VK_PIPELINE_STAGE_2_NONE);
  EXPECT_EQ(present.access(), VK_ACCESS_2_NONE);
  EXPECT_EQ(present.layout(), VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
  EXPECT_FALSE(present.writes());
}

TEST(VulkanResourceAccessConverter, WritesExactlyWhenTheAccessHasAWriteBit) {
  for (int value = 0; value <= static_cast<int>(VulkanResourceAccess::kPresent); ++value) {
    const VulkanResourceAccess access = static_cast<VulkanResourceAccess>(value);
    const VulkanAccessScope scope = VulkanResourceAccessConverter::Run(access);
    EXPECT_EQ(scope.writes(), HasWriteAccess(scope.access())) << value;
    EXPECT_EQ(scope.stages() == VK_PIPELINE_STAGE_2_NONE, scope.access() == VK_ACCESS_2_NONE)
        << value;
  }
}

}  // namespace phase::infrastructure::vulkan

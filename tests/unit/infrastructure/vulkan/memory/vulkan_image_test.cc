#include "infrastructure/vulkan/memory/vulkan_image.h"

#include <gtest/gtest.h>

#include <stdexcept>

#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanImageTest, DerivesTheAspectFromTheFormat) {
  EXPECT_EQ(VulkanImage::AspectOf(VK_FORMAT_R8G8B8A8_UNORM), VK_IMAGE_ASPECT_COLOR_BIT);
  EXPECT_EQ(VulkanImage::AspectOf(VK_FORMAT_D32_SFLOAT), VK_IMAGE_ASPECT_DEPTH_BIT);
  EXPECT_EQ(VulkanImage::AspectOf(VK_FORMAT_D24_UNORM_S8_UINT),
            VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT);
}

TEST(VulkanImageTest, CreatesAViewAndMatchesItsDescription) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanImageDescription description{32, 16, VK_FORMAT_R32G32B32A32_SFLOAT,
                                           VK_IMAGE_USAGE_STORAGE_BIT};
  const VulkanImage image(device->allocator(), description);
  ASSERT_TRUE(image.is_valid());
  EXPECT_NE(image.view(), VK_NULL_HANDLE);
  EXPECT_TRUE(image.Matches(description));
  VulkanImageDescription taller = description;
  taller.set_height(17);
  EXPECT_FALSE(image.Matches(taller));
  EXPECT_THROW(VulkanImage(device->allocator(),
                           {0, 16, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT}),
               std::invalid_argument);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::vulkan

#include "infrastructure/vulkan/device/vulkan_result_name_converter.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::vulkan {

TEST(VulkanResultNameConverter, NamesKnownResultsAndNumbersUnknownOnes) {
  EXPECT_EQ(VulkanResultNameConverter::Run(VK_SUCCESS), "VK_SUCCESS");
  EXPECT_EQ(VulkanResultNameConverter::Run(VK_TIMEOUT), "VK_TIMEOUT");
  EXPECT_EQ(VulkanResultNameConverter::Run(VK_ERROR_DEVICE_LOST), "VK_ERROR_DEVICE_LOST");
  EXPECT_EQ(VulkanResultNameConverter::Run(VK_ERROR_OUT_OF_DEVICE_MEMORY),
            "VK_ERROR_OUT_OF_DEVICE_MEMORY");
  EXPECT_EQ(VulkanResultNameConverter::Run(VK_ERROR_INCOMPATIBLE_DRIVER),
            "VK_ERROR_INCOMPATIBLE_DRIVER");
  EXPECT_EQ(VulkanResultNameConverter::Run(static_cast<VkResult>(-12345)), "VkResult(-12345)");
}

}  // namespace phase::infrastructure::vulkan

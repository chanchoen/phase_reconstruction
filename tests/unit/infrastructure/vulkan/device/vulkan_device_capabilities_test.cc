#include "infrastructure/vulkan/device/vulkan_device_capabilities.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace phase::infrastructure::vulkan {

TEST(VulkanDeviceCapabilitiesTest, KeepsTheValuesItIsGiven) {
  VulkanDeviceCapabilities capabilities;
  EXPECT_EQ(capabilities.api_version(), 0u);
  EXPECT_FALSE(capabilities.dynamic_rendering());
  capabilities.set_api_version(VK_API_VERSION_1_3);
  capabilities.set_subgroup_size(32);
  capabilities.set_compute_full_subgroups(true);
  capabilities.device_extensions().push_back("VK_KHR_push_descriptor");
  EXPECT_EQ(capabilities.api_version(), VK_API_VERSION_1_3);
  EXPECT_EQ(capabilities.subgroup_size(), 32u);
  EXPECT_TRUE(capabilities.compute_full_subgroups());
  EXPECT_EQ(capabilities.device_extensions(), std::vector<std::string>{"VK_KHR_push_descriptor"});
}

}  // namespace phase::infrastructure::vulkan

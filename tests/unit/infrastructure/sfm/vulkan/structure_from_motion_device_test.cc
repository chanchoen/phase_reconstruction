#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"

#include <gtest/gtest.h>

#include <memory>

#include "infrastructure/sfm/vulkan/sfm_vulkan_test_support.h"

namespace phase::infrastructure::sfm {

TEST(StructureFromMotionDeviceTest, HandsOutTheDeviceItIsGiven) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable.";
  }
  StructureFromMotionDevice holder(device);

  EXPECT_EQ(holder.Acquire(), device);
}

TEST(StructureFromMotionDeviceTest, MakesOneDeviceAndKeepsIt) {
  if (test_support::SharedSfmVulkanDevice() == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable.";
  }
  StructureFromMotionDevice holder;

  const std::shared_ptr<vulkan::VulkanDevice> first = holder.Acquire();

  ASSERT_NE(first, nullptr);
  EXPECT_EQ(holder.Acquire(), first);
}

}  // namespace phase::infrastructure::sfm

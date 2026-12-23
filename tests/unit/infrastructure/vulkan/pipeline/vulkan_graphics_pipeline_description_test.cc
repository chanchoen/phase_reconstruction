#include "infrastructure/vulkan/pipeline/vulkan_graphics_pipeline_description.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::vulkan {

TEST(VulkanGraphicsPipelineDescriptionTest, KeepsTheValuesItIsGiven) {
  VulkanGraphicsPipelineDescription value;
  value.set_depth_test(true);
  EXPECT_EQ(value.depth_test(), true);
  value.set_depth_write(true);
  EXPECT_EQ(value.depth_write(), true);
}

}  // namespace phase::infrastructure::vulkan

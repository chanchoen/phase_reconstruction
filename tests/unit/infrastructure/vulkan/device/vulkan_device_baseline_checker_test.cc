#include "infrastructure/vulkan/device/vulkan_device_baseline_checker.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace phase::infrastructure::vulkan {

inline VulkanDeviceCapabilities BaselineCapabilities() {
  VulkanDeviceCapabilities capabilities;
  capabilities.set_api_version(VK_API_VERSION_1_3);
  capabilities.set_has_graphics_compute_queue(true);
  capabilities.set_dynamic_rendering(true);
  capabilities.set_synchronization2(true);
  capabilities.set_timeline_semaphore(true);
  capabilities.set_storage_image_write_without_format(true);
  capabilities.set_maintenance4(true);
  capabilities.set_subgroup_operations(VulkanDeviceBaselineChecker::kRequiredSubgroupOperations_);
  capabilities.set_subgroup_stages(VK_SHADER_STAGE_COMPUTE_BIT);
  capabilities.set_subgroup_size(32);
  capabilities.set_min_subgroup_size(16);
  capabilities.set_max_subgroup_size(64);
  capabilities.set_required_subgroup_size_stages(VK_SHADER_STAGE_COMPUTE_BIT);
  capabilities.set_subgroup_size_control(true);
  capabilities.set_compute_full_subgroups(true);
  capabilities.set_device_extensions({VulkanDeviceBaselineChecker::kPushDescriptorExtension_});
  return capabilities;
}

TEST(VulkanDeviceBaselineCheckerTest, AcceptsTheBaselineDevice) {
  EXPECT_EQ(VulkanDeviceBaselineChecker::Run(BaselineCapabilities()), "");
}

TEST(VulkanDeviceBaselineCheckerTest, NamesTheFirstMissingRequirement) {
  VulkanDeviceCapabilities old_version = BaselineCapabilities();
  old_version.set_api_version(VK_API_VERSION_1_2);
  EXPECT_NE(VulkanDeviceBaselineChecker::Run(old_version).find("Vulkan 1.2"), std::string::npos);

  VulkanDeviceCapabilities no_timeline = BaselineCapabilities();
  no_timeline.set_timeline_semaphore(false);
  EXPECT_NE(VulkanDeviceBaselineChecker::Run(no_timeline).find("timelineSemaphore"),
            std::string::npos);

  VulkanDeviceCapabilities no_push = BaselineCapabilities();
  no_push.device_extensions().clear();
  EXPECT_NE(VulkanDeviceBaselineChecker::Run(no_push).find("VK_KHR_push_descriptor"),
            std::string::npos);

  VulkanDeviceCapabilities no_shuffle = BaselineCapabilities();
  no_shuffle.set_subgroup_operations(no_shuffle.subgroup_operations() &
                                     ~VK_SUBGROUP_FEATURE_SHUFFLE_BIT);
  EXPECT_NE(VulkanDeviceBaselineChecker::Run(no_shuffle).find("subgroup"), std::string::npos);

  VulkanDeviceCapabilities no_compute_subgroups = BaselineCapabilities();
  no_compute_subgroups.set_subgroup_stages(VK_SHADER_STAGE_FRAGMENT_BIT);
  EXPECT_NE(VulkanDeviceBaselineChecker::Run(no_compute_subgroups).find("compute"),
            std::string::npos);
}

TEST(VulkanDeviceBaselineCheckerTest, RequiresFullThirtyTwoWideComputeSubgroups) {
  VulkanDeviceCapabilities no_size_control = BaselineCapabilities();
  no_size_control.set_subgroup_size_control(false);
  VulkanDeviceCapabilities no_full_subgroups = BaselineCapabilities();
  no_full_subgroups.set_compute_full_subgroups(false);
  VulkanDeviceCapabilities no_compute_stage = BaselineCapabilities();
  no_compute_stage.set_required_subgroup_size_stages(VK_SHADER_STAGE_FRAGMENT_BIT);
  no_compute_stage.set_subgroup_size(16);
  VulkanDeviceCapabilities only_sixty_four = BaselineCapabilities();
  only_sixty_four.set_min_subgroup_size(64);
  VulkanDeviceCapabilities only_sixteen = BaselineCapabilities();
  only_sixteen.set_max_subgroup_size(16);
  for (const VulkanDeviceCapabilities& capabilities :
       {no_size_control, no_full_subgroups, no_compute_stage, only_sixty_four, only_sixteen}) {
    EXPECT_NE(VulkanDeviceBaselineChecker::Run(capabilities).find("32-wide"), std::string::npos);
  }
  VulkanDeviceCapabilities exactly_thirty_two = BaselineCapabilities();
  exactly_thirty_two.set_min_subgroup_size(32);
  exactly_thirty_two.set_max_subgroup_size(32);
  EXPECT_EQ(VulkanDeviceBaselineChecker::Run(exactly_thirty_two), "");
}

TEST(VulkanDeviceBaselineCheckerTest,
     AcceptsADefaultThirtyTwoWideSubgroupWithoutSizeControlStages) {
  VulkanDeviceCapabilities fixed = BaselineCapabilities();
  fixed.set_required_subgroup_size_stages(0);
  fixed.set_min_subgroup_size(32);
  fixed.set_max_subgroup_size(32);
  EXPECT_EQ(VulkanDeviceBaselineChecker::Run(fixed), "");
  VulkanDeviceCapabilities narrower_elsewhere = fixed;
  narrower_elsewhere.set_min_subgroup_size(4);
  EXPECT_EQ(VulkanDeviceBaselineChecker::Run(narrower_elsewhere), "");
  VulkanDeviceCapabilities default_sixteen = narrower_elsewhere;
  default_sixteen.set_subgroup_size(16);
  EXPECT_NE(VulkanDeviceBaselineChecker::Run(default_sixteen).find("32-wide"), std::string::npos);
  fixed.set_compute_full_subgroups(false);
  EXPECT_NE(VulkanDeviceBaselineChecker::Run(fixed).find("32-wide"), std::string::npos);
}

TEST(VulkanDeviceBaselineCheckerTest, AcceptsEverySubgroupSizeFromFourToOneHundredTwentyEight) {
  for (std::uint32_t size : {4u, 8u, 16u, 32u, 64u, 128u}) {
    VulkanDeviceCapabilities capabilities = BaselineCapabilities();
    capabilities.set_subgroup_size(size);
    EXPECT_EQ(VulkanDeviceBaselineChecker::Run(capabilities), "") << size;
  }
  for (std::uint32_t size : {0u, 2u, 24u, 256u}) {
    VulkanDeviceCapabilities capabilities = BaselineCapabilities();
    capabilities.set_subgroup_size(size);
    EXPECT_NE(VulkanDeviceBaselineChecker::Run(capabilities), "") << size;
  }
}

TEST(VulkanDeviceBaselineCheckerTest, EnablesPortabilityAndBudgetOnlyWhereOffered) {
  VulkanDeviceCapabilities capabilities = BaselineCapabilities();
  EXPECT_EQ(VulkanDeviceBaselineChecker::EnabledExtensions(capabilities, {}),
            std::vector<std::string>{VulkanDeviceBaselineChecker::kPushDescriptorExtension_});

  capabilities.device_extensions().emplace_back(
      VulkanDeviceBaselineChecker::kPortabilitySubsetExtension_);
  capabilities.device_extensions().emplace_back(
      VulkanDeviceBaselineChecker::kMemoryBudgetExtension_);
  capabilities.device_extensions().emplace_back("VK_KHR_external_memory_win32");
  const std::vector<std::string> enabled = VulkanDeviceBaselineChecker::EnabledExtensions(
      capabilities, {"VK_KHR_external_memory_win32", "VK_EXT_not_offered",
                     VulkanDeviceBaselineChecker::kPushDescriptorExtension_});
  EXPECT_EQ(enabled,
            (std::vector<std::string>{VulkanDeviceBaselineChecker::kPushDescriptorExtension_,
                                      VulkanDeviceBaselineChecker::kPortabilitySubsetExtension_,
                                      VulkanDeviceBaselineChecker::kMemoryBudgetExtension_,
                                      "VK_KHR_external_memory_win32"}));
}

}  // namespace phase::infrastructure::vulkan

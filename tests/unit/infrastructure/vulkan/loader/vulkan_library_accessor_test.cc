#include "infrastructure/vulkan/loader/vulkan_library_accessor.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace phase::infrastructure::vulkan {

TEST(VulkanLibraryAccessor, OpensThePlatformLoader) {
  const std::unique_ptr<VulkanLibraryAccessor> library = VulkanLibraryAccessor::Open({});
  if (library == nullptr) {
    GTEST_SKIP() << "No Vulkan runtime is installed on this host.";
  }
  EXPECT_NE(library->get_instance_proc_address(), nullptr);
  const std::vector<std::string> names = VulkanLibraryAccessor::DefaultLibraryNames();
  EXPECT_NE(std::find(names.begin(), names.end(), library->library_name()), names.end());
  EXPECT_NE(library->get_instance_proc_address()(VK_NULL_HANDLE, "vkCreateInstance"), nullptr);
  EXPECT_EQ(library->driver_get_instance_proc_address() != nullptr,
            VulkanLibraryAccessor::DriverLibraryName().has_value());
}

TEST(VulkanLibraryAccessor, TriesTheNamesInOrderAndReportsNoneAsNull) {
  EXPECT_EQ(VulkanLibraryAccessor::Open({"phase_missing_vulkan_runtime"}), nullptr);
  EXPECT_EQ(VulkanLibraryAccessor::Open({"phase_missing_vulkan_runtime", "another_missing_name"}),
            nullptr);
  const std::vector<std::string> defaults = VulkanLibraryAccessor::DefaultLibraryNames();
  ASSERT_FALSE(defaults.empty());
  std::vector<std::string> names = {"phase_missing_vulkan_runtime"};
  names.insert(names.end(), defaults.begin(), defaults.end());
  const std::unique_ptr<VulkanLibraryAccessor> library = VulkanLibraryAccessor::Open(names);
  if (library == nullptr) {
    GTEST_SKIP() << "No Vulkan runtime is installed on this host.";
  }
  EXPECT_NE(library->library_name(), "phase_missing_vulkan_runtime");
}

}  // namespace phase::infrastructure::vulkan

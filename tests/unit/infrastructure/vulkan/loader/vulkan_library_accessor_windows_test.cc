#include "infrastructure/vulkan/loader/vulkan_library_accessor.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace phase::infrastructure::vulkan {

TEST(VulkanLibraryAccessorWindows, LoadsTheVulkanLoaderDll) {
  EXPECT_EQ(VulkanLibraryAccessor::DefaultLibraryNames(),
            std::vector<std::string>({"vulkan-1.dll"}));
}

TEST(VulkanLibraryAccessorWindows, LetsTheLoaderFindTheInstalledDrivers) {
  EXPECT_FALSE(VulkanLibraryAccessor::DriverLibraryName().has_value());
}

}  // namespace phase::infrastructure::vulkan

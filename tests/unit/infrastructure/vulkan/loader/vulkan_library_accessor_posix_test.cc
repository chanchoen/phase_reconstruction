#include "infrastructure/vulkan/loader/vulkan_library_accessor.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace phase::infrastructure::vulkan {

TEST(VulkanLibraryAccessorPosix, TriesTheVersionedLoaderBeforeTheDevelopmentLink) {
  EXPECT_EQ(VulkanLibraryAccessor::DefaultLibraryNames(),
            std::vector<std::string>({"libvulkan.so.1", "libvulkan.so"}));
}

TEST(VulkanLibraryAccessorPosix, LetsTheLoaderFindTheInstalledDrivers) {
  EXPECT_FALSE(VulkanLibraryAccessor::DriverLibraryName().has_value());
}

}  // namespace phase::infrastructure::vulkan

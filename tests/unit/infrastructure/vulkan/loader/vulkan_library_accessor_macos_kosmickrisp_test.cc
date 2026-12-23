#include "infrastructure/vulkan/loader/vulkan_library_accessor.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "core/io/path/path_text_converter.h"
#include "infrastructure/platform/current_platform.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanLibraryAccessorMacos, OpensOnlyTheBundledLoaderAndKosmicKrispBesideTheEngine) {
  const std::optional<std::filesystem::path> engine_directory =
      platform::current::EngineDirectoryReader::Run();
  ASSERT_TRUE(engine_directory.has_value());
  EXPECT_EQ(VulkanLibraryAccessor::DefaultLibraryNames(),
            std::vector<std::string>{
                core::io::PathTextConverter::Run(*engine_directory / "libvulkan.1.dylib")});
  EXPECT_EQ(VulkanLibraryAccessor::DriverLibraryName(),
            core::io::PathTextConverter::Run(*engine_directory / "libvulkan_kosmickrisp.dylib"));
}

}  // namespace phase::infrastructure::vulkan

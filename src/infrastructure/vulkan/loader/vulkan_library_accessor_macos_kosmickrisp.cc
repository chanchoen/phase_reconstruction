#include "infrastructure/vulkan/loader/vulkan_library_accessor.h"

#include <filesystem>
#include <optional>

#include "core/io/path/path_text_converter.h"

namespace phase::infrastructure::vulkan {

std::vector<std::string> VulkanLibraryAccessor::DefaultLibraryNames() {
  const std::optional<std::filesystem::path> engine_directory =
      platform::current::EngineDirectoryReader::Run();
  if (!engine_directory.has_value()) {
    return {};
  }
  return {core::io::PathTextConverter::Run(*engine_directory / "libvulkan.1.dylib")};
}

std::optional<std::string> VulkanLibraryAccessor::DriverLibraryName() {
  const std::optional<std::filesystem::path> engine_directory =
      platform::current::EngineDirectoryReader::Run();
  if (!engine_directory.has_value()) {
    return std::nullopt;
  }
  return core::io::PathTextConverter::Run(*engine_directory / "libvulkan_kosmickrisp.dylib");
}

}  // namespace phase::infrastructure::vulkan

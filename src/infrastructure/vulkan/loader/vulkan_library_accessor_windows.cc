#include "infrastructure/vulkan/loader/vulkan_library_accessor.h"

namespace phase::infrastructure::vulkan {

std::vector<std::string> VulkanLibraryAccessor::DefaultLibraryNames() {
  return {"vulkan-1.dll"};
}

std::optional<std::string> VulkanLibraryAccessor::DriverLibraryName() {
  return std::nullopt;
}

}  // namespace phase::infrastructure::vulkan

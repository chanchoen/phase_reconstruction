#ifndef INFRASTRUCTURE_VULKAN_LOADER_VULKAN_LIBRARY_ACCESSOR_H_
#define INFRASTRUCTURE_VULKAN_LOADER_VULKAN_LIBRARY_ACCESSOR_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "infrastructure/platform/current_platform.h"
#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

class VulkanLibraryAccessor {
 public:
  static constexpr const char* kLoaderEntryName_ = "vkGetInstanceProcAddr";
  static constexpr const char* kDriverEntryName_ = "vk_icdGetInstanceProcAddr";

  static std::vector<std::string> DefaultLibraryNames();
  static std::optional<std::string> DriverLibraryName();

  static std::unique_ptr<VulkanLibraryAccessor> Open(const std::vector<std::string>& library_names);

  ~VulkanLibraryAccessor();
  VulkanLibraryAccessor(const VulkanLibraryAccessor&) = delete;
  VulkanLibraryAccessor& operator=(const VulkanLibraryAccessor&) = delete;

  PFN_vkGetInstanceProcAddr get_instance_proc_address() const;
  PFN_vkGetInstanceProcAddrLUNARG driver_get_instance_proc_address() const;
  const std::string& library_name() const;

 private:
  VulkanLibraryAccessor(std::unique_ptr<platform::current::SharedLibrary> library,
                        PFN_vkGetInstanceProcAddr get_instance_proc_address,
                        std::string library_name);

  static void* OpenSymbol(const std::string& name, const char* symbol_name,
                          std::unique_ptr<platform::current::SharedLibrary>* library);
  bool OpenDriver(const std::string& name);
  template <typename Function>
  static Function ConvertSymbol(void* symbol);

  std::unique_ptr<platform::current::SharedLibrary> library_;
  std::unique_ptr<platform::current::SharedLibrary> driver_library_;
  PFN_vkGetInstanceProcAddr get_instance_proc_address_ = nullptr;
  PFN_vkGetInstanceProcAddrLUNARG driver_get_instance_proc_address_ = nullptr;
  std::string library_name_;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_LOADER_VULKAN_LIBRARY_ACCESSOR_H_

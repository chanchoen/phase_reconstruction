#include "infrastructure/vulkan/device/vulkan_instance_creator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "infrastructure/vulkan/device/vulkan_extension_enumerator.h"
#include "infrastructure/vulkan/device/vulkan_function_loader.h"
#include "infrastructure/vulkan/device/vulkan_instance_extension_calculator.h"
#include "infrastructure/vulkan/loader/vulkan_library_accessor.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanInstanceCreatorTest, CreatesAnInstanceWithTheSelectedExtensions) {
  if (vulkan::test_support::SharedVulkanContext() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const std::unique_ptr<VulkanLibraryAccessor> library = VulkanLibraryAccessor::Open({});
  ASSERT_NE(library, nullptr);
  VulkanDeviceHandles handles;
  VulkanFunctionLoader::LoadGlobalFunctions(library->get_instance_proc_address(),
                                            &handles.global_functions());
  const PFN_vkGetInstanceProcAddrLUNARG driver = library->driver_get_instance_proc_address();
  std::optional<std::vector<std::string>> driver_offered;
  if (driver != nullptr) {
    driver_offered = VulkanExtensionEnumerator::DriverInstanceExtensionNames(driver);
  }
  const VulkanInstanceExtensionSelection selection = VulkanInstanceExtensionCalculator::Run(
      VulkanExtensionEnumerator::InstanceExtensionNames(handles, nullptr),
      {VK_KHR_SURFACE_EXTENSION_NAME}, driver_offered, std::nullopt);
  EXPECT_EQ(selection.loads_driver_directly(), driver != nullptr);
  if (driver != nullptr) {
    EXPECT_NE(std::find(selection.enabled().begin(), selection.enabled().end(),
                        VK_KHR_SURFACE_EXTENSION_NAME),
              selection.enabled().end())
        << "the bundled driver's own surface extension is enabled through the loader";
  }
  constexpr bool kUsesMetalArgumentBuffers = true;
  ASSERT_EQ(
      VulkanInstanceCreator::Run(selection, driver, kUsesMetalArgumentBuffers, nullptr, &handles),
      VK_SUCCESS);
  ASSERT_NE(handles.instance(), VK_NULL_HANDLE);
  ASSERT_EQ(VulkanFunctionLoader::LoadInstanceFunctions(&handles), nullptr);
  std::uint32_t device_count = 0;
  EXPECT_EQ(handles.instance_functions().vkEnumeratePhysicalDevices(handles.instance(),
                                                                    &device_count, nullptr),
            VK_SUCCESS);
  EXPECT_GT(device_count, 0u);
  handles.instance_functions().vkDestroyInstance(handles.instance(), nullptr);
}

}  // namespace phase::infrastructure::vulkan

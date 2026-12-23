#include "infrastructure/vulkan/device/vulkan_device_context.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "infrastructure/vulkan/device/vulkan_device_handles.h"
#include "infrastructure/vulkan/device/vulkan_validation_log.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanDeviceContext, CreatesAVulkan13DeviceWithItsQueue) {
  VulkanDeviceContext* context = vulkan::test_support::SharedVulkanContext();
  if (context == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  EXPECT_FALSE(context->device_name().empty());
  EXPECT_TRUE(context->device().unsuitable_reason().empty());
  EXPECT_GE(context->device().api_version(), static_cast<std::uint32_t>(VK_API_VERSION_1_3));
  const VulkanDeviceHandles& handles = context->handles();
  EXPECT_NE(handles.instance(), VK_NULL_HANDLE);
  EXPECT_NE(handles.physical_device(), VK_NULL_HANDLE);
  EXPECT_NE(handles.device(), VK_NULL_HANDLE);
  EXPECT_NE(handles.queue(), VK_NULL_HANDLE);
  EXPECT_NE(handles.functions().vkQueueSubmit2, nullptr);
  EXPECT_NE(handles.functions().vkCmdPipelineBarrier2, nullptr);
  EXPECT_GT(handles.memory_properties().memoryTypeCount, 0u);
  EXPECT_GE(handles.limits().maxImageDimension2D, 4096u);
  EXPECT_EQ(handles.messenger() != VK_NULL_HANDLE, context->validation_enabled());
  EXPECT_EQ(context->validation_error_count(), 0)
      << vulkan::test_support::ValidationReport(*context);
}

TEST(VulkanDeviceContext, PrefersTheMostCapableDeviceType) {
  VulkanDeviceContext* context = vulkan::test_support::SharedVulkanContext();
  if (context == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  bool has_discrete = false;
  for (const auto& description : VulkanDeviceContext::AvailableDevices()) {
    has_discrete = has_discrete || (description.unsuitable_reason().empty() &&
                                    description.type() == VulkanDeviceType::kDiscreteGpu);
  }
  if (has_discrete) {
    EXPECT_EQ(context->device().type(), VulkanDeviceType::kDiscreteGpu);
  }
}

TEST(VulkanDeviceContext, SelectsEveryDeviceByUuidAndAdapterLuid) {
  if (vulkan::test_support::SharedVulkanContext() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  std::string reason;
  const std::vector<VulkanDeviceDescription> descriptions =
      VulkanDeviceContext::AvailableDevices(&reason);
  ASSERT_FALSE(descriptions.empty()) << reason;
  for (const auto& description : descriptions) {
    VulkanDeviceOptions by_uuid;
    by_uuid.set_device_uuid(description.device_uuid());
    std::string uuid_reason;
    const std::unique_ptr<VulkanDeviceContext> uuid_context =
        VulkanDeviceContext::Create(by_uuid, &uuid_reason);
    if (!description.unsuitable_reason().empty()) {
      EXPECT_EQ(uuid_context, nullptr) << description.name();
      EXPECT_NE(uuid_reason.find(description.unsuitable_reason()), std::string::npos)
          << uuid_reason;
      continue;
    }
    ASSERT_NE(uuid_context, nullptr) << description.name() << ": " << uuid_reason;
    EXPECT_EQ(uuid_context->device().device_uuid(), description.device_uuid());
    EXPECT_EQ(uuid_context->device_name(), description.name());
    if (description.adapter_luid().has_value()) {
      VulkanDeviceOptions by_luid;
      by_luid.set_adapter_luid(description.adapter_luid());
      const std::unique_ptr<VulkanDeviceContext> luid_context =
          VulkanDeviceContext::Create(by_luid);
      ASSERT_NE(luid_context, nullptr) << description.name();
      EXPECT_EQ(luid_context->device().adapter_luid(), description.adapter_luid());
      EXPECT_EQ(luid_context->device().device_uuid(), description.device_uuid());
    }
  }
}

TEST(VulkanDeviceContext, ReportsAnUnknownAdapterAsUnavailable) {
  if (vulkan::test_support::SharedVulkanContext() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanDeviceOptions by_luid;
  by_luid.set_adapter_luid(
      std::array<std::uint8_t, 8>{0xff, 0xee, 0xdd, 0xcc, 0xbb, 0xaa, 0x99, 0x88});
  std::string reason;
  EXPECT_EQ(VulkanDeviceContext::Create(by_luid, &reason), nullptr);
  EXPECT_NE(reason.find("adapter LUID"), std::string::npos) << reason;

  VulkanDeviceOptions by_uuid;
  by_uuid.set_device_uuid(std::array<std::uint8_t, 16>{});
  by_uuid.device_uuid()->fill(0xa5);
  EXPECT_EQ(VulkanDeviceContext::Create(by_uuid, &reason), nullptr);
  EXPECT_NE(reason.find("device UUID"), std::string::npos) << reason;
}

TEST(VulkanDeviceContext, ReportsAMissingRuntimeAsUnavailable) {
  VulkanDeviceOptions options;
  options.set_runtime_library_names({"phase_missing_vulkan_runtime"});
  options.set_enable_validation(true);
  std::string reason;
  EXPECT_EQ(VulkanDeviceContext::Create(options, &reason), nullptr);
  EXPECT_NE(reason.find("No Vulkan runtime"), std::string::npos) << reason;
  EXPECT_EQ(VulkanDeviceContext::Create(options), nullptr);
}

TEST(VulkanDeviceContext, RecordsTheValidationLayerErrors) {
  if (vulkan::test_support::SharedVulkanContext() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const vulkan::test_support::SharedVulkanDevice device =
      vulkan::test_support::CreateValidatedVulkanDevice(VulkanDeviceOptions{});
  ASSERT_NE(device.device, nullptr) << device.unavailable_reason;
  if (!device.device->context().validation_enabled()) {
    GTEST_SKIP() << "The Vulkan validation layer is not installed on this host.";
  }
  const VulkanDeviceContext& context = device.device->context();
  const VulkanDeviceHandles& handles = context.handles();
  const VkMemoryPropertyFlags host_visible =
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
  std::uint32_t memory_type = handles.memory_properties().memoryTypeCount;
  for (std::uint32_t type = 0; type < handles.memory_properties().memoryTypeCount; ++type) {
    if ((handles.memory_properties().memoryTypes[type].propertyFlags & host_visible) ==
        host_visible) {
      memory_type = type;
      break;
    }
  }
  ASSERT_LT(memory_type, handles.memory_properties().memoryTypeCount);
  VkMemoryAllocateInfo allocate_info{};
  allocate_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocate_info.allocationSize = 256;
  allocate_info.memoryTypeIndex = memory_type;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  ASSERT_EQ(
      handles.functions().vkAllocateMemory(handles.device(), &allocate_info, nullptr, &memory),
      VK_SUCCESS);
  void* first_mapping = nullptr;
  ASSERT_EQ(handles.functions().vkMapMemory(handles.device(), memory, 0, VK_WHOLE_SIZE, 0,
                                            &first_mapping),
            VK_SUCCESS);
  EXPECT_EQ(context.validation_error_count(), 0);
  void* second_mapping = nullptr;
  static_cast<void>(handles.functions().vkMapMemory(handles.device(), memory, 0, VK_WHOLE_SIZE, 0,
                                                    &second_mapping));
  ASSERT_GT(context.validation_error_count(), 0);
  EXPECT_NE(context.validation_errors().at(0).find("vkMapMemory"), std::string::npos)
      << context.validation_errors().at(0);
  handles.functions().vkUnmapMemory(handles.device(), memory);
  handles.functions().vkFreeMemory(handles.device(), memory, nullptr);
}

TEST(VulkanDeviceContext, ReportsLeakedObjectsToAnOutlivingLog) {
  if (vulkan::test_support::SharedVulkanContext() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanDeviceOptions options;
  options.set_enable_validation(true);
  options.set_validation_log(std::make_shared<VulkanValidationLog>());
  std::unique_ptr<VulkanDeviceContext> clean = VulkanDeviceContext::Create(options);
  ASSERT_NE(clean, nullptr);
  if (!clean->validation_enabled()) {
    GTEST_SKIP() << "The Vulkan validation layer is not installed on this host.";
  }
  clean.reset();
  EXPECT_EQ(options.validation_log()->error_count(), 0);

  const std::shared_ptr<VulkanValidationLog> leak_log = std::make_shared<VulkanValidationLog>();
  options.set_validation_log(leak_log);
  std::unique_ptr<VulkanDeviceContext> leaking = VulkanDeviceContext::Create(options);
  ASSERT_NE(leaking, nullptr);
  const VulkanDeviceHandles& handles = leaking->handles();
  VkBufferCreateInfo buffer_info{};
  buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  buffer_info.size = 256;
  buffer_info.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
  buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  VkBuffer leaked = VK_NULL_HANDLE;
  ASSERT_EQ(handles.functions().vkCreateBuffer(handles.device(), &buffer_info, nullptr, &leaked),
            VK_SUCCESS);
  EXPECT_EQ(leak_log->error_count(), 0);
  leaking.reset();
  ASSERT_GT(leak_log->error_count(), 0);
  bool names_the_leak = false;
  for (const auto& error : leak_log->errors()) {
    names_the_leak = names_the_leak || error.find("05137") != std::string::npos;
  }
  EXPECT_TRUE(names_the_leak) << leak_log->errors().at(0);
}

TEST(VulkanDeviceContext, IndependentContextsCoexist) {
  VulkanDeviceContext* shared = vulkan::test_support::SharedVulkanContext();
  if (shared == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const std::unique_ptr<VulkanDeviceContext> second =
      VulkanDeviceContext::Create(VulkanDeviceOptions{});
  ASSERT_NE(second, nullptr);
  EXPECT_FALSE(second->validation_enabled());
  EXPECT_EQ(second->validation_error_count(), 0);
  EXPECT_TRUE(second->validation_errors().empty());
  EXPECT_EQ(second->device_name(), shared->device_name());
  EXPECT_NE(second->handles().device(), shared->handles().device());
}

TEST(VulkanDeviceContext, ContextsOpenedAtOnceOnSeveralThreadsAllOpen) {
  constexpr std::size_t kThreadCount = 4;
  std::vector<std::unique_ptr<VulkanDeviceContext>> contexts(kThreadCount);
  std::vector<std::string> reasons(kThreadCount);
  std::vector<std::thread> threads;
  for (std::size_t index = 0; index < kThreadCount; ++index) {
    threads.emplace_back([&contexts, &reasons, index] {
      contexts[index] = VulkanDeviceContext::Create(VulkanDeviceOptions{}, &reasons[index]);
    });
  }
  for (std::thread& thread : threads) {
    thread.join();
  }
  if (vulkan::test_support::SharedVulkanContext() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  for (std::size_t index = 0; index < kThreadCount; ++index) {
    EXPECT_NE(contexts[index], nullptr) << reasons[index];
  }
}

TEST(VulkanDeviceContext, EnablesOptionalDeviceExtensionsOnlyWhenOffered) {
  VulkanDeviceContext* shared = vulkan::test_support::SharedVulkanContext();
  if (shared == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanDeviceHandles& handles = shared->handles();
  std::uint32_t count = 0;
  ASSERT_EQ(handles.instance_functions().vkEnumerateDeviceExtensionProperties(
                handles.physical_device(), nullptr, &count, nullptr),
            VK_SUCCESS);
  std::vector<VkExtensionProperties> extensions(count);
  ASSERT_EQ(handles.instance_functions().vkEnumerateDeviceExtensionProperties(
                handles.physical_device(), nullptr, &count, extensions.data()),
            VK_SUCCESS);
  std::string offered;
  for (const auto* candidate : {"VK_KHR_external_memory_win32", "VK_KHR_external_memory_fd",
                                "VK_EXT_external_memory_host", "VK_KHR_external_semaphore_win32"}) {
    for (const auto& extension : extensions) {
      if (offered.empty() && std::string(extension.extensionName) == candidate) {
        offered = candidate;
      }
    }
  }
  if (offered.empty()) {
    GTEST_SKIP() << shared->device_name() << " offers none of the candidate extensions.";
  }
  EXPECT_FALSE(shared->has_device_extension(offered));

  VulkanDeviceOptions options;
  options.set_enable_validation(true);
  options.set_device_uuid(shared->device().device_uuid());
  options.set_optional_device_extensions({"VK_PHASE_not_an_extension", offered, offered});
  std::string reason;
  const std::unique_ptr<VulkanDeviceContext> context =
      VulkanDeviceContext::Create(options, &reason);
  ASSERT_NE(context, nullptr) << reason;
  EXPECT_TRUE(context->has_device_extension(offered));
  EXPECT_FALSE(context->has_device_extension("VK_PHASE_not_an_extension"));
  EXPECT_EQ(context->validation_error_count(), 0)
      << vulkan::test_support::ValidationReport(*context);
}

}  // namespace phase::infrastructure::vulkan

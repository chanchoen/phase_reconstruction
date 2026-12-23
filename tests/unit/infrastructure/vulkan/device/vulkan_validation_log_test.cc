#include "infrastructure/vulkan/device/vulkan_validation_log.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace phase::infrastructure::vulkan {

static VkDebugUtilsMessengerCallbackDataEXT MakeMessage(const char* id_name, const char* text) {
  VkDebugUtilsMessengerCallbackDataEXT data{};
  data.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT;
  data.pMessageIdName = id_name;
  data.pMessage = text;
  return data;
}

TEST(VulkanValidationLog, KeepsOnlyErrorSeverityMessages) {
  VulkanValidationLog log;
  const VkDebugUtilsMessengerCallbackDataEXT warning = MakeMessage("Some-Warning", "harmless");
  EXPECT_EQ(
      VulkanValidationLog::Record(VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT,
                                  VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &warning, &log),
      VK_FALSE);
  EXPECT_EQ(log.error_count(), 0);

  const VkDebugUtilsMessengerCallbackDataEXT error =
      MakeMessage("VUID-vkCmdDispatch-None-08600", "descriptor not bound");
  EXPECT_EQ(
      VulkanValidationLog::Record(VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
                                  VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &error, &log),
      VK_FALSE);
  ASSERT_EQ(log.error_count(), 1);
  EXPECT_EQ(log.errors().at(0),
            "Vulkan validation error [VUID-vkCmdDispatch-None-08600]: descriptor not bound");

  const VkDebugUtilsMessengerCallbackDataEXT bare = MakeMessage(nullptr, nullptr);
  VulkanValidationLog::Record(VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
                              VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT, &bare, &log);
  ASSERT_EQ(log.error_count(), 2);
  EXPECT_EQ(log.errors().at(1), "Vulkan validation error");
  EXPECT_EQ(
      VulkanValidationLog::Record(VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
                                  VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT, &bare, nullptr),
      VK_FALSE);
}

TEST(VulkanValidationLog, CountsEveryErrorButKeepsABoundedNumberOfTexts) {
  VulkanValidationLog log;
  const VkDebugUtilsMessengerCallbackDataEXT error = MakeMessage("VUID-x", "repeated");
  for (int index = 0; index < 1000; ++index) {
    VulkanValidationLog::Record(VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
                                VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &error, &log);
  }
  EXPECT_EQ(log.error_count(), 1000);
  const std::vector<std::string> errors = log.errors();
  EXPECT_FALSE(errors.empty());
  EXPECT_LT(errors.size(), 1000u);
}

}  // namespace phase::infrastructure::vulkan

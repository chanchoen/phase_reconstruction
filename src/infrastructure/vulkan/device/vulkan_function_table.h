#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_FUNCTION_TABLE_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_FUNCTION_TABLE_H_

#include "wrapped_external/vulkan_include.h"

#define PHASE_VULKAN_GLOBAL_FUNCTIONS(X) \
  X(vkCreateInstance)                    \
  X(vkEnumerateInstanceVersion)          \
  X(vkEnumerateInstanceLayerProperties)  \
  X(vkEnumerateInstanceExtensionProperties)

#define PHASE_VULKAN_INSTANCE_FUNCTIONS(X)     \
  X(vkDestroyInstance)                         \
  X(vkEnumeratePhysicalDevices)                \
  X(vkGetPhysicalDeviceProperties)             \
  X(vkGetPhysicalDeviceProperties2)            \
  X(vkGetPhysicalDeviceFeatures2)              \
  X(vkGetPhysicalDeviceFormatProperties)       \
  X(vkGetPhysicalDeviceImageFormatProperties2) \
  X(vkGetPhysicalDeviceQueueFamilyProperties)  \
  X(vkGetPhysicalDeviceMemoryProperties)       \
  X(vkGetPhysicalDeviceMemoryProperties2)      \
  X(vkEnumerateDeviceExtensionProperties)      \
  X(vkCreateDevice)                            \
  X(vkGetDeviceProcAddr)

#define PHASE_VULKAN_DEBUG_UTILS_FUNCTIONS(X) \
  X(vkCreateDebugUtilsMessengerEXT)           \
  X(vkDestroyDebugUtilsMessengerEXT)

#define PHASE_VULKAN_DEVICE_FUNCTIONS(X) \
  X(vkDestroyDevice)                     \
  X(vkGetDeviceQueue)                    \
  X(vkDeviceWaitIdle)                    \
  X(vkQueueSubmit2)                      \
  X(vkQueueWaitIdle)                     \
  X(vkCreateCommandPool)                 \
  X(vkDestroyCommandPool)                \
  X(vkResetCommandPool)                  \
  X(vkAllocateCommandBuffers)            \
  X(vkBeginCommandBuffer)                \
  X(vkEndCommandBuffer)                  \
  X(vkCreateFence)                       \
  X(vkDestroyFence)                      \
  X(vkResetFences)                       \
  X(vkWaitForFences)                     \
  X(vkCreateSemaphore)                   \
  X(vkDestroySemaphore)                  \
  X(vkWaitSemaphores)                    \
  X(vkSignalSemaphore)                   \
  X(vkGetSemaphoreCounterValue)          \
  X(vkAllocateMemory)                    \
  X(vkFreeMemory)                        \
  X(vkMapMemory)                         \
  X(vkUnmapMemory)                       \
  X(vkFlushMappedMemoryRanges)           \
  X(vkInvalidateMappedMemoryRanges)      \
  X(vkCreateBuffer)                      \
  X(vkDestroyBuffer)                     \
  X(vkGetBufferMemoryRequirements)       \
  X(vkGetBufferMemoryRequirements2)      \
  X(vkBindBufferMemory)                  \
  X(vkBindBufferMemory2)                 \
  X(vkCreateImage)                       \
  X(vkDestroyImage)                      \
  X(vkGetImageMemoryRequirements)        \
  X(vkGetImageMemoryRequirements2)       \
  X(vkBindImageMemory)                   \
  X(vkBindImageMemory2)                  \
  X(vkGetDeviceBufferMemoryRequirements) \
  X(vkGetDeviceImageMemoryRequirements)  \
  X(vkCreateImageView)                   \
  X(vkDestroyImageView)                  \
  X(vkCreateSampler)                     \
  X(vkDestroySampler)                    \
  X(vkCreateShaderModule)                \
  X(vkDestroyShaderModule)               \
  X(vkCreateDescriptorSetLayout)         \
  X(vkDestroyDescriptorSetLayout)        \
  X(vkCreatePipelineLayout)              \
  X(vkDestroyPipelineLayout)             \
  X(vkCreatePipelineCache)               \
  X(vkDestroyPipelineCache)              \
  X(vkGetPipelineCacheData)              \
  X(vkCreateComputePipelines)            \
  X(vkCreateGraphicsPipelines)           \
  X(vkDestroyPipeline)                   \
  X(vkCreateDescriptorPool)              \
  X(vkDestroyDescriptorPool)             \
  X(vkAllocateDescriptorSets)            \
  X(vkUpdateDescriptorSets)              \
  X(vkCmdBindPipeline)                   \
  X(vkCmdBindDescriptorSets)             \
  X(vkCmdPushConstants)                  \
  X(vkCmdDispatch)                       \
  X(vkCmdDispatchIndirect)               \
  X(vkCmdPipelineBarrier2)               \
  X(vkCmdCopyBuffer)                     \
  X(vkCmdFillBuffer)                     \
  X(vkCmdUpdateBuffer)                   \
  X(vkCmdCopyImage)                      \
  X(vkCmdBlitImage)                      \
  X(vkCmdClearColorImage)                \
  X(vkCmdCopyImageToBuffer)              \
  X(vkCmdCopyBufferToImage)              \
  X(vkCmdBeginRendering)                 \
  X(vkCmdEndRendering)                   \
  X(vkCmdSetViewport)                    \
  X(vkCmdSetScissor)                     \
  X(vkCmdBindIndexBuffer)                \
  X(vkCmdBindVertexBuffers)              \
  X(vkCmdDraw)                           \
  X(vkCmdDrawIndexed)                    \
  X(vkCmdDrawIndirect)                   \
  X(vkCmdDrawIndexedIndirect)

#define PHASE_VULKAN_PUSH_DESCRIPTOR_FUNCTIONS(X) X(vkCmdPushDescriptorSetKHR)

#define PHASE_VULKAN_FUNCTION_POINTER(name) PFN_##name name = nullptr;

namespace phase::infrastructure::vulkan {

struct VulkanGlobalFunctions {
  PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr = nullptr;
  PHASE_VULKAN_GLOBAL_FUNCTIONS(PHASE_VULKAN_FUNCTION_POINTER)
};

struct VulkanInstanceFunctions {
  PHASE_VULKAN_INSTANCE_FUNCTIONS(PHASE_VULKAN_FUNCTION_POINTER)
};

struct VulkanDebugUtilsFunctions {
  PHASE_VULKAN_DEBUG_UTILS_FUNCTIONS(PHASE_VULKAN_FUNCTION_POINTER)
};

struct VulkanDeviceFunctions {
  PHASE_VULKAN_DEVICE_FUNCTIONS(PHASE_VULKAN_FUNCTION_POINTER)
  PHASE_VULKAN_PUSH_DESCRIPTOR_FUNCTIONS(PHASE_VULKAN_FUNCTION_POINTER)
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_FUNCTION_TABLE_H_

#ifndef INFRASTRUCTURE_VULKAN_COMPUTE_VULKAN_COMPUTE_RECORDING_H_
#define INFRASTRUCTURE_VULKAN_COMPUTE_VULKAN_COMPUTE_RECORDING_H_

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"
#include "infrastructure/vulkan/render_graph/vulkan_render_graph.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::vulkan {

class VulkanBufferUse {
 public:
  VulkanBufferUse() = default;
  VulkanBufferUse(const VulkanBuffer* buffer,
                  VulkanResourceAccess access = VulkanResourceAccess::kComputeRead,
                  VkDeviceSize offset = 0, VkDeviceSize range = VK_WHOLE_SIZE);
  const VulkanBuffer* buffer() const;
  VulkanResourceAccess access() const;
  VkDeviceSize offset() const;
  VkDeviceSize range() const;

 private:
  const VulkanBuffer* buffer_ = nullptr;
  VulkanResourceAccess access_ = VulkanResourceAccess::kComputeRead;
  VkDeviceSize offset_ = 0;
  VkDeviceSize range_ = VK_WHOLE_SIZE;
};

class VulkanComputeRecording {
 public:
  VulkanComputeRecording(VulkanDevice& device, VulkanFrameRing& frames, VulkanStagingRing& uploads);
  ~VulkanComputeRecording();
  VulkanComputeRecording(const VulkanComputeRecording&) = delete;
  VulkanComputeRecording& operator=(const VulkanComputeRecording&) = delete;

  void Dispatch(const VulkanComputeKernel& kernel, const std::vector<VulkanBufferUse>& buffers,
                const void* push_constants, std::uint32_t push_constant_bytes,
                std::uint32_t group_count_x, std::uint32_t group_count_y = 1,
                std::uint32_t group_count_z = 1);
  void DispatchIndirect(const VulkanComputeKernel& kernel,
                        const std::vector<VulkanBufferUse>& buffers, const void* push_constants,
                        std::uint32_t push_constant_bytes, const VulkanBuffer& arguments);
  void Upload(VulkanBuffer& destination, const void* data, std::size_t byte_count,
              std::size_t destination_offset = 0);
  void Fill(const VulkanBuffer& destination, std::uint32_t value, std::size_t byte_count,
            std::size_t offset = 0);
  void Copy(const VulkanBuffer& source, const VulkanBuffer& destination, std::size_t byte_count);
  void PrepareHostRead(const VulkanBuffer& source, const VulkanBuffer& destination,
                       std::size_t byte_count);
  void MakeHostReadable(const VulkanBuffer& buffer);

  void SubmitAndWait();
  std::uint64_t Submit();

  bool is_open() const;

 private:
  static bool IsCompute(VulkanResourceAccess access);
  bool IsDirectlyWritable(const VulkanBuffer& destination) const;
  bool IsRingIdle() const;
  static VulkanResourceAccess MergedComputeAccess(VulkanResourceAccess first,
                                                  VulkanResourceAccess second);
  VulkanRenderGraphResourceId Resource(const VulkanBuffer& buffer);
  void AddDispatch(const VulkanComputeKernel& kernel, const std::vector<VulkanBufferUse>& buffers,
                   const void* push_constants, std::uint32_t push_constant_bytes,
                   std::uint32_t group_count_x, std::uint32_t group_count_y,
                   std::uint32_t group_count_z, const VulkanBuffer* arguments);

  VulkanDevice& device_;
  VulkanFrameRing& frames_;
  VulkanStagingRing& uploads_;
  VkCommandBuffer command_buffer_ = VK_NULL_HANDLE;
  VulkanRenderGraph graph_;
  std::map<VkBuffer, VulkanRenderGraphResourceId> resources_;
  bool is_open_ = true;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_COMPUTE_VULKAN_COMPUTE_RECORDING_H_

#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <vector>

#include "infrastructure/vulkan/pipeline/vulkan_descriptor_writer.h"

namespace phase::infrastructure::vulkan {

VulkanComputeRecording::VulkanComputeRecording(VulkanDevice& device, VulkanFrameRing& frames,
                                               VulkanStagingRing& uploads)
    : device_(device), frames_(frames), uploads_(uploads), graph_(device.handles()) {
  uploads_.Reclaim(frames_.CompletedValue());
  command_buffer_ = frames_.Begin();
}

VulkanComputeRecording::~VulkanComputeRecording() = default;

VulkanResourceAccess VulkanComputeRecording::MergedComputeAccess(VulkanResourceAccess first,
                                                                 VulkanResourceAccess second) {
  if (!IsCompute(first) || !IsCompute(second)) {
    throw std::invalid_argument("A compute pass binds one buffer with non-compute accesses.");
  }
  return VulkanResourceAccess::kComputeReadWrite;
}

VulkanRenderGraphResourceId VulkanComputeRecording::Resource(const VulkanBuffer& buffer) {
  if (!buffer.is_valid()) {
    throw std::invalid_argument("A compute pass needs allocated buffers.");
  }
  const auto found = resources_.find(buffer.buffer());
  if (found != resources_.end()) {
    return found->second;
  }
  const VulkanRenderGraphResourceId resource = graph_.ImportBuffer(buffer.buffer());
  resources_.emplace(buffer.buffer(), resource);
  return resource;
}

void VulkanComputeRecording::Dispatch(const VulkanComputeKernel& kernel,
                                      const std::vector<VulkanBufferUse>& buffers,
                                      const void* push_constants, std::uint32_t push_constant_bytes,
                                      std::uint32_t group_count_x, std::uint32_t group_count_y,
                                      std::uint32_t group_count_z) {
  AddDispatch(kernel, buffers, push_constants, push_constant_bytes, group_count_x, group_count_y,
              group_count_z, nullptr);
}

void VulkanComputeRecording::DispatchIndirect(const VulkanComputeKernel& kernel,
                                              const std::vector<VulkanBufferUse>& buffers,
                                              const void* push_constants,
                                              std::uint32_t push_constant_bytes,
                                              const VulkanBuffer& arguments) {
  AddDispatch(kernel, buffers, push_constants, push_constant_bytes, 0, 0, 0, &arguments);
}

void VulkanComputeRecording::AddDispatch(
    const VulkanComputeKernel& kernel, const std::vector<VulkanBufferUse>& buffers,
    const void* push_constants, std::uint32_t push_constant_bytes, std::uint32_t group_count_x,
    std::uint32_t group_count_y, std::uint32_t group_count_z, const VulkanBuffer* arguments) {
  if (!is_open_) {
    throw std::logic_error("The compute recording was already submitted.");
  }
  if (buffers.size() != kernel.storage_buffer_count()) {
    throw std::invalid_argument("The " + kernel.name() + " pass binds " +
                                std::to_string(kernel.storage_buffer_count()) + " buffers, not " +
                                std::to_string(buffers.size()) + ".");
  }
  std::vector<VulkanResourceUse> uses;
  std::vector<VulkanBufferUse> bound = buffers;
  for (const auto& use : buffers) {
    const VulkanRenderGraphResourceId resource = Resource(*use.buffer());
    const std::vector<VulkanResourceUse>::iterator same = std::find_if(
        uses.begin(), uses.end(),
        [resource](const VulkanResourceUse& existing) { return existing.resource() == resource; });
    if (same == uses.end()) {
      uses.push_back({resource, use.access()});
    } else if (same->access() != use.access()) {
      *same =
          VulkanResourceUse(same->resource(), MergedComputeAccess(same->access(), use.access()));
    }
  }
  if (arguments != nullptr) {
    uses.push_back({Resource(*arguments), VulkanResourceAccess::kIndirectRead});
  }
  std::vector<std::uint8_t> constants(push_constant_bytes);
  if (push_constant_bytes > 0) {
    std::memcpy(constants.data(), push_constants, push_constant_bytes);
  }
  const VulkanComputeKernel* bound_kernel = &kernel;
  const VkBuffer argument_buffer = arguments != nullptr ? arguments->buffer() : VK_NULL_HANDLE;
  graph_.AddPass(kernel.name(), uses,
                 [bound_kernel, bound, constants, group_count_x, group_count_y, group_count_z,
                  argument_buffer](VkCommandBuffer command_buffer) {
                   bound_kernel->pipeline().Bind(command_buffer);
                   VulkanDescriptorWriter writer(bound_kernel->layout());
                   for (std::size_t binding = 0; binding < bound.size(); ++binding) {
                     const VulkanBufferUse& use = bound[binding];
                     const VkDeviceSize range = use.range() == VK_WHOLE_SIZE
                                                    ? use.buffer()->byte_count() - use.offset()
                                                    : use.range();
                     writer.Buffer(bound_kernel->buffer_binding(binding), use.buffer()->buffer(),
                                   use.offset(), range);
                   }
                   writer.Push(command_buffer, VK_PIPELINE_BIND_POINT_COMPUTE);
                   bound_kernel->layout().PushConstants(
                       command_buffer, constants.data(),
                       static_cast<std::uint32_t>(constants.size()));
                   if (argument_buffer != VK_NULL_HANDLE) {
                     bound_kernel->pipeline().DispatchIndirect(command_buffer, argument_buffer);
                   } else {
                     bound_kernel->pipeline().Dispatch(command_buffer, group_count_x, group_count_y,
                                                       group_count_z);
                   }
                 });
}

void VulkanComputeRecording::Upload(VulkanBuffer& destination, const void* data,
                                    std::size_t byte_count, std::size_t destination_offset) {
  if (byte_count == 0) {
    return;
  }
  if (destination_offset > destination.byte_count() ||
      byte_count > destination.byte_count() - destination_offset) {
    throw std::out_of_range("The upload exceeds the destination buffer.");
  }
  if (IsDirectlyWritable(destination)) {
    destination.Write(data, byte_count, destination_offset);
    return;
  }
  const VulkanStagingAllocation staging = uploads_.Allocate(byte_count, frames_.recording_value());
  std::memcpy(staging.data(), data, byte_count);
  const VkBuffer source = staging.buffer();
  const VkDeviceSize source_offset = staging.offset();
  const VkBuffer target = destination.buffer();
  const VulkanDeviceFunctions* functions = &device_.handles().functions();
  graph_.AddPass("upload", {{Resource(destination), VulkanResourceAccess::kTransferWrite}},
                 [functions, source, source_offset, target, destination_offset,
                  byte_count](VkCommandBuffer command_buffer) {
                   const VkBufferCopy region{source_offset, destination_offset, byte_count};
                   functions->vkCmdCopyBuffer(command_buffer, source, target, 1, &region);
                 });
}

bool VulkanComputeRecording::IsDirectlyWritable(const VulkanBuffer& destination) const {
  if (!destination.is_host_visible() || resources_.count(destination.buffer()) > 0) {
    return false;
  }
  return destination.kind() == VulkanMemoryKind::kHostUpload || IsRingIdle();
}

bool VulkanComputeRecording::IsRingIdle() const {
  return frames_.CompletedValue() >= frames_.last_submitted_value();
}

void VulkanComputeRecording::Fill(const VulkanBuffer& destination, std::uint32_t value,
                                  std::size_t byte_count, std::size_t offset) {
  if (byte_count == 0) {
    return;
  }
  if (offset % sizeof(std::uint32_t) != 0 || offset >= destination.byte_count()) {
    throw std::out_of_range("The fill starts outside the buffer or off a word.");
  }
  const VkBuffer target = destination.buffer();
  const VkDeviceSize size = (static_cast<VkDeviceSize>(byte_count) + 3) & ~VkDeviceSize{3};
  const VkDeviceSize clipped = std::min<VkDeviceSize>(size, destination.byte_count() - offset);
  const VkDeviceSize start = offset;
  const VulkanDeviceFunctions* functions = &device_.handles().functions();
  graph_.AddPass("fill", {{Resource(destination), VulkanResourceAccess::kTransferWrite}},
                 [functions, target, start, clipped, value](VkCommandBuffer command_buffer) {
                   functions->vkCmdFillBuffer(command_buffer, target, start, clipped, value);
                 });
}

void VulkanComputeRecording::Copy(const VulkanBuffer& source, const VulkanBuffer& destination,
                                  std::size_t byte_count) {
  if (byte_count == 0) {
    return;
  }
  if (byte_count > source.byte_count() || byte_count > destination.byte_count()) {
    throw std::out_of_range("The copy exceeds a buffer.");
  }
  const VkBuffer from = source.buffer();
  const VkBuffer to = destination.buffer();
  const VulkanDeviceFunctions* functions = &device_.handles().functions();
  graph_.AddPass("copy",
                 {{Resource(source), VulkanResourceAccess::kTransferRead},
                  {Resource(destination), VulkanResourceAccess::kTransferWrite}},
                 [functions, from, to, byte_count](VkCommandBuffer command_buffer) {
                   const VkBufferCopy region{0, 0, byte_count};
                   functions->vkCmdCopyBuffer(command_buffer, from, to, 1, &region);
                 });
}

void VulkanComputeRecording::PrepareHostRead(const VulkanBuffer& source,
                                             const VulkanBuffer& destination,
                                             std::size_t byte_count) {
  if (&source != &destination) {
    Copy(source, destination, byte_count);
  }
  MakeHostReadable(destination);
}

void VulkanComputeRecording::MakeHostReadable(const VulkanBuffer& buffer) {
  graph_.Transition(Resource(buffer), VulkanResourceAccess::kHostRead);
}

void VulkanComputeRecording::SubmitAndWait() {
  if (!is_open_) {
    throw std::logic_error("The compute recording was already submitted.");
  }
  is_open_ = false;
  graph_.Execute(command_buffer_);
  uploads_.FlushPending();
  frames_.SubmitAndWait();
  uploads_.Reclaim(frames_.CompletedValue());
}

std::uint64_t VulkanComputeRecording::Submit() {
  if (!is_open_) {
    throw std::logic_error("The compute recording was already submitted.");
  }
  is_open_ = false;
  graph_.Execute(command_buffer_);
  uploads_.FlushPending();
  return frames_.Submit();
}

bool VulkanComputeRecording::IsCompute(VulkanResourceAccess access) {
  return access == VulkanResourceAccess::kComputeRead ||
         access == VulkanResourceAccess::kComputeWrite ||
         access == VulkanResourceAccess::kComputeReadWrite;
}

VulkanBufferUse::VulkanBufferUse(const VulkanBuffer* buffer, VulkanResourceAccess access,
                                 VkDeviceSize offset, VkDeviceSize range)
    : buffer_(buffer), access_(access), offset_(offset), range_(range) {}

const VulkanBuffer* VulkanBufferUse::buffer() const {
  return buffer_;
}

VulkanResourceAccess VulkanBufferUse::access() const {
  return access_;
}

VkDeviceSize VulkanBufferUse::offset() const {
  return offset_;
}

VkDeviceSize VulkanBufferUse::range() const {
  return range_;
}

bool VulkanComputeRecording::is_open() const {
  return is_open_;
}

}  // namespace phase::infrastructure::vulkan

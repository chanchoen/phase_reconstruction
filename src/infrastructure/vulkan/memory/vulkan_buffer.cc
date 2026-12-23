#include "infrastructure/vulkan/memory/vulkan_buffer.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <string>
#include <utility>

#include "wrapped_external/vma_include.h"

#include "infrastructure/vulkan/device/vulkan_device_handles.h"
#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

VulkanBuffer::VulkanBuffer(const VulkanAllocator& allocator, VkDeviceSize byte_count,
                           VkBufferUsageFlags usage, VulkanMemoryKind kind,
                           VulkanMemoryPriority priority)
    : allocator_(&allocator),
      byte_count_(std::max(byte_count, kMinimumByteCount_)),
      usage_(CalculateUsage(usage, kind)),
      kind_(kind) {
  VkBufferCreateInfo buffer_info{};
  buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  buffer_info.size = byte_count_;
  buffer_info.usage = usage_;
  buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  const VmaAllocationCreateInfo allocation_info =
      CalculateAllocationInfo(allocator, kind, priority);
  VmaAllocationInfo result_info{};
  const VkResult result = vmaCreateBuffer(allocator.handle(), &buffer_info, &allocation_info,
                                          &buffer_, &allocation_, &result_info);
  if (result == VK_ERROR_OUT_OF_DEVICE_MEMORY || result == VK_ERROR_OUT_OF_HOST_MEMORY) {
    buffer_ = VK_NULL_HANDLE;
    allocation_ = nullptr;
    throw std::runtime_error("The Vulkan device has no memory left for a buffer of " +
                             std::to_string(byte_count_) + " bytes.");
  }
  VulkanResultValidator::Run(result, "vmaCreateBuffer");
  mapped_ = result_info.pMappedData;
  ReadMemoryProperties();
}

VmaAllocationCreateInfo VulkanBuffer::CalculateAllocationInfo(const VulkanAllocator& allocator,
                                                              VulkanMemoryKind kind,
                                                              VulkanMemoryPriority priority) {
  VmaAllocationCreateInfo allocation_info{};
  allocation_info.usage = VMA_MEMORY_USAGE_AUTO;
  allocation_info.priority = CalculatePriorityValue(priority);
  switch (kind) {
    case VulkanMemoryKind::kDeviceLocal:
      allocation_info.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
      if (allocator.handles().is_unified_memory()) {
        allocation_info.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                                VMA_ALLOCATION_CREATE_MAPPED_BIT;
      }
      break;
    case VulkanMemoryKind::kHostUpload:
      allocation_info.flags =
          VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
      break;
    case VulkanMemoryKind::kHostReadback:
      allocation_info.flags =
          VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
      break;
  }
  return allocation_info;
}

float VulkanBuffer::CalculatePriorityValue(VulkanMemoryPriority priority) {
  switch (priority) {
    case VulkanMemoryPriority::kEvictable:
      return kEvictablePriority_;
    case VulkanMemoryPriority::kNormal:
      return kNormalPriority_;
    case VulkanMemoryPriority::kResident:
      return kResidentPriority_;
  }
  return kNormalPriority_;
}

void VulkanBuffer::ReadMemoryProperties() {
  VkMemoryPropertyFlags flags = 0;
  vmaGetAllocationMemoryProperties(allocator_->handle(), allocation_, &flags);
  is_host_cached_ = (flags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT) != 0;
}

VulkanBuffer::~VulkanBuffer() {
  Release();
}

VkBufferUsageFlags VulkanBuffer::CalculateUsage(VkBufferUsageFlags usage, VulkanMemoryKind kind) {
  return kind == VulkanMemoryKind::kHostReadback ? usage : usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
}

VulkanBuffer::VulkanBuffer(VulkanBuffer&& other) noexcept
    : allocator_(other.allocator_),
      allocation_(std::exchange(other.allocation_, nullptr)),
      buffer_(std::exchange(other.buffer_, VK_NULL_HANDLE)),
      byte_count_(std::exchange(other.byte_count_, 0)),
      usage_(other.usage_),
      kind_(other.kind_),
      mapped_(std::exchange(other.mapped_, nullptr)),
      is_host_cached_(std::exchange(other.is_host_cached_, false)) {}

VulkanBuffer& VulkanBuffer::operator=(VulkanBuffer&& other) noexcept {
  if (this != &other) {
    Release();
    allocator_ = other.allocator_;
    allocation_ = std::exchange(other.allocation_, nullptr);
    buffer_ = std::exchange(other.buffer_, VK_NULL_HANDLE);
    byte_count_ = std::exchange(other.byte_count_, 0);
    usage_ = other.usage_;
    kind_ = other.kind_;
    mapped_ = std::exchange(other.mapped_, nullptr);
    is_host_cached_ = std::exchange(other.is_host_cached_, false);
  }
  return *this;
}

void VulkanBuffer::Write(const void* source, std::size_t byte_count, std::size_t offset) {
  CheckHostRange(offset, byte_count);
  if (byte_count == 0) {
    return;
  }
  std::memcpy(static_cast<std::byte*>(mapped_) + offset, source, byte_count);
  Flush(offset, byte_count);
}

void VulkanBuffer::Read(void* destination, std::size_t byte_count, std::size_t offset) const {
  CheckHostRange(offset, byte_count);
  if (byte_count == 0) {
    return;
  }
  VulkanResultValidator::Run(
      vmaInvalidateAllocation(allocator_->handle(), allocation_, offset, byte_count),
      "vmaInvalidateAllocation");
  std::memcpy(destination, static_cast<const std::byte*>(mapped_) + offset, byte_count);
}

void VulkanBuffer::Flush(std::size_t offset, std::size_t byte_count) {
  CheckHostRange(offset, byte_count);
  VulkanResultValidator::Run(
      vmaFlushAllocation(allocator_->handle(), allocation_, offset, byte_count),
      "vmaFlushAllocation");
}

void VulkanBuffer::CheckHostRange(std::size_t offset, std::size_t byte_count) const {
  if (mapped_ == nullptr) {
    throw std::logic_error("This Vulkan buffer is not host visible.");
  }
  if (offset > byte_count_ || byte_count > byte_count_ - offset) {
    throw std::out_of_range("The host access exceeds the Vulkan buffer.");
  }
}

void VulkanBuffer::Release() noexcept {
  if (buffer_ != VK_NULL_HANDLE) {
    vmaDestroyBuffer(allocator_->handle(), buffer_, allocation_);
    buffer_ = VK_NULL_HANDLE;
    allocation_ = nullptr;
    mapped_ = nullptr;
    is_host_cached_ = false;
  }
}

bool VulkanBuffer::is_valid() const {
  return buffer_ != VK_NULL_HANDLE;
}

VkBuffer VulkanBuffer::buffer() const {
  return buffer_;
}

VkDeviceSize VulkanBuffer::byte_count() const {
  return byte_count_;
}

VkBufferUsageFlags VulkanBuffer::usage() const {
  return usage_;
}

VulkanMemoryKind VulkanBuffer::kind() const {
  return kind_;
}

bool VulkanBuffer::is_host_visible() const {
  return mapped_ != nullptr;
}

bool VulkanBuffer::is_host_readable() const {
  return mapped_ != nullptr && is_host_cached_;
}

void* VulkanBuffer::mapped() const {
  return mapped_;
}

}  // namespace phase::infrastructure::vulkan

#include "infrastructure/vulkan/memory/vulkan_buffer_pool.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "core/ports/reconstruction/splat_rasterizer_resource_exhausted_error.h"
#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

VulkanBufferPool::VulkanBufferPool(const VulkanAllocator& allocator,
                                   std::vector<VulkanBufferPoolSlot> slots, std::string owner_name,
                                   Retire retire)
    : allocator_(allocator),
      slots_(std::move(slots)),
      buffers_(slots_.size()),
      owner_name_(std::move(owner_name)),
      retire_(std::move(retire)) {}

std::size_t VulkanBufferPool::GrownCapacity(std::size_t requested_bytes,
                                            std::size_t current_bytes) {
  const std::size_t with_headroom =
      std::max(requested_bytes, current_bytes + current_bytes / kGrowthDivisor_);
  return (with_headroom + kAllocationGranularity_ - 1) / kAllocationGranularity_ *
         kAllocationGranularity_;
}

VulkanBuffer& VulkanBufferPool::Acquire(std::size_t slot, std::size_t bytes) {
  if (slot >= slots_.size()) {
    throw std::out_of_range("The buffer pool has no such slot.");
  }
  VulkanBuffer& current = buffers_[slot];
  const std::size_t requested = std::max<std::size_t>(bytes, 1);
  if (current.is_valid() && current.byte_count() >= requested) {
    return current;
  }
  const VulkanBufferPoolSlot& description = slots_[slot];
  const VulkanDeviceHandles& handles = allocator_.handles();
  const std::size_t current_bytes = current.is_valid() ? current.byte_count() : 0;
  const std::size_t max_length = (description.usage() & VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) != 0
                                     ? handles.limits().maxStorageBufferRange
                                     : static_cast<std::size_t>(-1);
  std::size_t capacity = GrownCapacity(requested, current_bytes);
  const bool counts_against_budget = description.kind() == VulkanMemoryKind::kDeviceLocal;
  const VulkanMemoryBudget budget = allocator_.DeviceLocalBudget();
  const std::size_t others =
      budget.usage_bytes() >= current_bytes ? budget.usage_bytes() - current_bytes : 0;
  if (ExceedsBudget(capacity, others, budget.budget_bytes(), counts_against_budget) ||
      capacity > max_length) {
    capacity = requested;
  }
  if (capacity > max_length) {
    ThrowExhausted(capacity, max_length, "the largest storage buffer this Vulkan device binds");
  }
  if (ExceedsBudget(capacity, others, budget.budget_bytes(), counts_against_budget)) {
    ThrowExhausted(others + capacity, budget.budget_bytes(),
                   "the memory budget of this Vulkan device");
  }
  if (current.is_valid()) {
    if (retire_ != nullptr) {
      retire_(std::move(current));
    }
    current = VulkanBuffer();
  }
  try {
    current = VulkanBuffer(allocator_, capacity, description.usage(), description.kind(),
                           description.priority());
  } catch (const std::runtime_error&) {
    ThrowExhausted(others + capacity, budget.budget_bytes(), "what Vulkan could allocate");
  }
  ++allocation_count_;
  return current;
}

void VulkanBufferPool::Release(std::size_t slot) {
  if (slot >= slots_.size()) {
    throw std::out_of_range("The buffer pool has no such slot.");
  }
  VulkanBuffer& buffer = buffers_[slot];
  if (buffer.is_valid() && retire_ != nullptr) {
    retire_(std::move(buffer));
  }
  buffer = VulkanBuffer();
}

void VulkanBufferPool::ReleaseAll() {
  for (auto& buffer : buffers_) {
    if (buffer.is_valid() && retire_ != nullptr) {
      retire_(std::move(buffer));
    }
    buffer = VulkanBuffer();
  }
}

std::size_t VulkanBufferPool::pooled_bytes() const {
  std::size_t total = 0;
  for (const auto& buffer : buffers_) {
    total += buffer.is_valid() ? static_cast<std::size_t>(buffer.byte_count()) : 0;
  }
  return total;
}

std::size_t VulkanBufferPool::largest_buffer_bytes(std::size_t slot) const {
  return slot < buffers_.size() && buffers_[slot].is_valid()
             ? static_cast<std::size_t>(buffers_[slot].byte_count())
             : 0;
}

void VulkanBufferPool::ThrowExhausted(std::size_t required_bytes, std::size_t available_bytes,
                                      const char* reason) {
  ReleaseAll();
  const std::string message =
      "The Vulkan " + owner_name_ + " needs " +
      std::to_string(static_cast<long long>(static_cast<double>(required_bytes) / kMebibyte_)) +
      " MiB of GPU memory, more than " + reason + " (" +
      std::to_string(static_cast<long long>(static_cast<double>(available_bytes) / kMebibyte_)) +
      " MiB). Lower Gaussian Cap (max_gaussian_count) or Max Long Side (max_long_side).";
  throw core::ports::SplatRasterizerResourceExhaustedError(message, required_bytes,
                                                           available_bytes);
}

bool VulkanBufferPool::ExceedsBudget(std::size_t bytes_wanted, std::size_t others,
                                     std::size_t budget_bytes, bool counts_against_budget) {
  return counts_against_budget && budget_bytes > 0 && others + bytes_wanted > budget_bytes;
}

VulkanBufferPoolSlot::VulkanBufferPoolSlot(VkBufferUsageFlags usage, VulkanMemoryKind kind,
                                           VulkanMemoryPriority priority)
    : usage_(usage), kind_(kind), priority_(priority) {}

VkBufferUsageFlags VulkanBufferPoolSlot::usage() const {
  return usage_;
}

VulkanMemoryKind VulkanBufferPoolSlot::kind() const {
  return kind_;
}

VulkanMemoryPriority VulkanBufferPoolSlot::priority() const {
  return priority_;
}

std::size_t VulkanBufferPool::allocation_count() const {
  return allocation_count_;
}

}  // namespace phase::infrastructure::vulkan

#ifndef INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_IMAGE_H_
#define INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_IMAGE_H_

#include <cstdint>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/memory/vulkan_allocator.h"

struct VmaAllocation_T;

namespace phase::infrastructure::vulkan {

class VulkanImageDescription {
 public:
  VulkanImageDescription() = default;
  VulkanImageDescription(int width, int height = 0, VkFormat format = VK_FORMAT_UNDEFINED,
                         VkImageUsageFlags usage = 0,
                         VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT,
                         std::uint32_t mip_levels = 1);
  int width() const;
  int height() const;
  VkFormat format() const;
  VkImageUsageFlags usage() const;
  VkSampleCountFlagBits samples() const;
  std::uint32_t mip_levels() const;
  void set_width(int width);
  void set_height(int height);
  void set_format(VkFormat format);
  void set_usage(VkImageUsageFlags usage);
  void set_samples(VkSampleCountFlagBits samples);
  void set_mip_levels(std::uint32_t mip_levels);

 private:
  int width_ = 0;
  int height_ = 0;
  VkFormat format_ = VK_FORMAT_UNDEFINED;
  VkImageUsageFlags usage_ = 0;
  VkSampleCountFlagBits samples_ = VK_SAMPLE_COUNT_1_BIT;
  std::uint32_t mip_levels_ = 1;
};

class VulkanImage {
 public:
  VulkanImage() = default;
  VulkanImage(const VulkanAllocator& allocator, const VulkanImageDescription& description);
  ~VulkanImage();

  VulkanImage(const VulkanImage&) = delete;
  VulkanImage& operator=(const VulkanImage&) = delete;
  VulkanImage(VulkanImage&& other) noexcept;
  VulkanImage& operator=(VulkanImage&& other) noexcept;

  static VkImageAspectFlags AspectOf(VkFormat format);

  bool is_valid() const;
  VkImage image() const;
  VkImageView view() const;
  const VulkanImageDescription& description() const;
  VkFormat format() const;
  VkImageAspectFlags aspect() const;
  VkSampleCountFlagBits samples() const;
  int width() const;
  int height() const;
  bool Matches(const VulkanImageDescription& description) const;

 private:
  void Release() noexcept;

  const VulkanAllocator* allocator_ = nullptr;
  VmaAllocation_T* allocation_ = nullptr;
  VkImage image_ = VK_NULL_HANDLE;
  VkImageView view_ = VK_NULL_HANDLE;
  VulkanImageDescription description_;
  VkImageAspectFlags aspect_ = 0;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_IMAGE_H_

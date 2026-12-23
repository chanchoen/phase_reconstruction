#include "infrastructure/vulkan/memory/vulkan_image.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "wrapped_external/vma_include.h"

#include "infrastructure/vulkan/device/vulkan_device_handles.h"
#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

VulkanImage::VulkanImage(const VulkanAllocator& allocator,
                         const VulkanImageDescription& description)
    : allocator_(&allocator), description_(description), aspect_(AspectOf(description.format())) {
  if (description.width() <= 0 || description.height() <= 0 || description.mip_levels() == 0) {
    throw std::invalid_argument("A Vulkan image needs a positive size and at least one mip level.");
  }
  const VulkanDeviceHandles& handles = allocator.handles();
  const std::uint32_t largest_side = handles.limits().maxImageDimension2D;
  if (static_cast<std::uint32_t>(description.width()) > largest_side ||
      static_cast<std::uint32_t>(description.height()) > largest_side) {
    throw std::runtime_error("The image is larger than the Vulkan device's largest image.");
  }
  VkImageCreateInfo image_info{};
  image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  image_info.imageType = VK_IMAGE_TYPE_2D;
  image_info.format = description.format();
  image_info.extent = {static_cast<std::uint32_t>(description.width()),
                       static_cast<std::uint32_t>(description.height()), 1};
  image_info.mipLevels = description.mip_levels();
  image_info.arrayLayers = 1;
  image_info.samples = description.samples();
  image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
  image_info.usage = description.usage();
  image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  VmaAllocationCreateInfo allocation_info{};
  allocation_info.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
  const VkResult result = vmaCreateImage(allocator.handle(), &image_info, &allocation_info, &image_,
                                         &allocation_, nullptr);
  if (result == VK_ERROR_OUT_OF_DEVICE_MEMORY || result == VK_ERROR_OUT_OF_HOST_MEMORY) {
    image_ = VK_NULL_HANDLE;
    allocation_ = nullptr;
    throw std::runtime_error("The Vulkan device has no memory left for a " +
                             std::to_string(description.width()) + " x " +
                             std::to_string(description.height()) + " image.");
  }
  VulkanResultValidator::Run(result, "vmaCreateImage");
  const VkImageUsageFlags view_usages =
      VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT |
      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT |
      VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT;
  if ((description.usage() & view_usages) == 0) {
    return;
  }
  try {
    VkImageViewCreateInfo view_info{};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = image_;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = description.format();
    view_info.subresourceRange = {aspect_, 0, description.mip_levels(), 0, 1};
    VulkanResultValidator::Run(
        handles.functions().vkCreateImageView(handles.device(), &view_info, nullptr, &view_),
        "vkCreateImageView");
  } catch (...) {
    Release();
    throw;
  }
}

VulkanImage::~VulkanImage() {
  Release();
}

VulkanImage::VulkanImage(VulkanImage&& other) noexcept
    : allocator_(other.allocator_),
      allocation_(std::exchange(other.allocation_, nullptr)),
      image_(std::exchange(other.image_, VK_NULL_HANDLE)),
      view_(std::exchange(other.view_, VK_NULL_HANDLE)),
      description_(other.description_),
      aspect_(other.aspect_) {}

VulkanImage& VulkanImage::operator=(VulkanImage&& other) noexcept {
  if (this != &other) {
    Release();
    allocator_ = other.allocator_;
    allocation_ = std::exchange(other.allocation_, nullptr);
    image_ = std::exchange(other.image_, VK_NULL_HANDLE);
    view_ = std::exchange(other.view_, VK_NULL_HANDLE);
    description_ = other.description_;
    aspect_ = other.aspect_;
  }
  return *this;
}

VkImageAspectFlags VulkanImage::AspectOf(VkFormat format) {
  switch (format) {
    case VK_FORMAT_D16_UNORM:
    case VK_FORMAT_D32_SFLOAT:
    case VK_FORMAT_X8_D24_UNORM_PACK32:
      return VK_IMAGE_ASPECT_DEPTH_BIT;
    case VK_FORMAT_D16_UNORM_S8_UINT:
    case VK_FORMAT_D24_UNORM_S8_UINT:
    case VK_FORMAT_D32_SFLOAT_S8_UINT:
      return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
    default:
      return VK_IMAGE_ASPECT_COLOR_BIT;
  }
}

bool VulkanImage::Matches(const VulkanImageDescription& description) const {
  return image_ != VK_NULL_HANDLE && description_.width() == description.width() &&
         description_.height() == description.height() &&
         description_.format() == description.format() &&
         description_.usage() == description.usage() &&
         description_.samples() == description.samples() &&
         description_.mip_levels() == description.mip_levels();
}

void VulkanImage::Release() noexcept {
  if (view_ != VK_NULL_HANDLE) {
    const VulkanDeviceHandles& handles = allocator_->handles();
    handles.functions().vkDestroyImageView(handles.device(), view_, nullptr);
    view_ = VK_NULL_HANDLE;
  }
  if (image_ != VK_NULL_HANDLE) {
    vmaDestroyImage(allocator_->handle(), image_, allocation_);
    image_ = VK_NULL_HANDLE;
    allocation_ = nullptr;
  }
}

VulkanImageDescription::VulkanImageDescription(int width, int height, VkFormat format,
                                               VkImageUsageFlags usage,
                                               VkSampleCountFlagBits samples,
                                               std::uint32_t mip_levels)
    : width_(width),
      height_(height),
      format_(format),
      usage_(usage),
      samples_(samples),
      mip_levels_(mip_levels) {}

int VulkanImageDescription::width() const {
  return width_;
}

int VulkanImageDescription::height() const {
  return height_;
}

VkFormat VulkanImageDescription::format() const {
  return format_;
}

VkImageUsageFlags VulkanImageDescription::usage() const {
  return usage_;
}

VkSampleCountFlagBits VulkanImageDescription::samples() const {
  return samples_;
}

std::uint32_t VulkanImageDescription::mip_levels() const {
  return mip_levels_;
}

void VulkanImageDescription::set_width(int width) {
  width_ = width;
}

void VulkanImageDescription::set_height(int height) {
  height_ = height;
}

void VulkanImageDescription::set_format(VkFormat format) {
  format_ = format;
}

void VulkanImageDescription::set_usage(VkImageUsageFlags usage) {
  usage_ = usage;
}

void VulkanImageDescription::set_samples(VkSampleCountFlagBits samples) {
  samples_ = samples;
}

void VulkanImageDescription::set_mip_levels(std::uint32_t mip_levels) {
  mip_levels_ = mip_levels;
}

bool VulkanImage::is_valid() const {
  return image_ != VK_NULL_HANDLE;
}

VkImage VulkanImage::image() const {
  return image_;
}

VkImageView VulkanImage::view() const {
  return view_;
}

const VulkanImageDescription& VulkanImage::description() const {
  return description_;
}

VkFormat VulkanImage::format() const {
  return description_.format();
}

VkImageAspectFlags VulkanImage::aspect() const {
  return aspect_;
}

VkSampleCountFlagBits VulkanImage::samples() const {
  return description_.samples();
}

int VulkanImage::width() const {
  return description_.width();
}

int VulkanImage::height() const {
  return description_.height();
}

}  // namespace phase::infrastructure::vulkan

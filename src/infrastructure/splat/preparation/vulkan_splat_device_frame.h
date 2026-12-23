#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_VULKAN_SPLAT_DEVICE_FRAME_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_VULKAN_SPLAT_DEVICE_FRAME_H_

#include "infrastructure/vulkan/memory/vulkan_buffer.h"

namespace phase::infrastructure::splat {

class VulkanSplatDeviceFrame {
 public:
  const vulkan::VulkanBuffer* sorted_splats() const;
  void set_sorted_splats(const vulkan::VulkanBuffer* sorted_splats);
  const vulkan::VulkanBuffer* sorted_depths() const;
  void set_sorted_depths(const vulkan::VulkanBuffer* sorted_depths);
  const vulkan::VulkanBuffer* tile_offsets() const;
  void set_tile_offsets(const vulkan::VulkanBuffer* tile_offsets);
  const vulkan::VulkanBuffer* tile_splats() const;
  void set_tile_splats(const vulkan::VulkanBuffer* tile_splats);
  const vulkan::VulkanBuffer* tile_positions() const;
  void set_tile_positions(const vulkan::VulkanBuffer* tile_positions);
  const vulkan::VulkanBuffer* entry_offsets() const;
  void set_entry_offsets(const vulkan::VulkanBuffer* entry_offsets);
  const vulkan::VulkanBuffer* sorted_indices() const;
  void set_sorted_indices(const vulkan::VulkanBuffer* sorted_indices);
  const vulkan::VulkanBuffer* sorted_compensations() const;
  void set_sorted_compensations(const vulkan::VulkanBuffer* sorted_compensations);
  const vulkan::VulkanBuffer* device_counts() const;
  void set_device_counts(const vulkan::VulkanBuffer* device_counts);
  int image_width() const;
  void set_image_width(int image_width);
  int image_height() const;
  void set_image_height(int image_height);
  int splat_count() const;
  void set_splat_count(int splat_count);
  int tile_size() const;
  void set_tile_size(int tile_size);
  int tile_count_x() const;
  void set_tile_count_x(int tile_count_x);
  int tile_count_y() const;
  void set_tile_count_y(int tile_count_y);
  int tile_entry_count() const;
  void set_tile_entry_count(int tile_entry_count);
  int band_row_begin() const;
  void set_band_row_begin(int band_row_begin);
  int band_row_end() const;
  void set_band_row_end(int band_row_end);

 private:
  const vulkan::VulkanBuffer* sorted_splats_ = nullptr;
  const vulkan::VulkanBuffer* sorted_depths_ = nullptr;
  const vulkan::VulkanBuffer* tile_offsets_ = nullptr;
  const vulkan::VulkanBuffer* tile_splats_ = nullptr;
  const vulkan::VulkanBuffer* tile_positions_ = nullptr;
  const vulkan::VulkanBuffer* entry_offsets_ = nullptr;
  const vulkan::VulkanBuffer* sorted_indices_ = nullptr;
  const vulkan::VulkanBuffer* sorted_compensations_ = nullptr;
  const vulkan::VulkanBuffer* device_counts_ = nullptr;
  int image_width_ = 0;
  int image_height_ = 0;
  int splat_count_ = 0;
  int tile_size_ = 0;
  int tile_count_x_ = 0;
  int tile_count_y_ = 0;
  int tile_entry_count_ = 0;
  int band_row_begin_ = 0;
  int band_row_end_ = 0;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_VULKAN_SPLAT_DEVICE_FRAME_H_

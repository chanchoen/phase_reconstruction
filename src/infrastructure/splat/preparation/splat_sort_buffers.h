#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_SORT_BUFFERS_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_SORT_BUFFERS_H_

#include <cstdint>

#include "infrastructure/vulkan/memory/vulkan_buffer.h"

namespace phase::infrastructure::splat {

class SplatSortBuffers {
 public:
  const vulkan::VulkanBuffer* projected() const;
  void set_projected(const vulkan::VulkanBuffer* projected);
  const vulkan::VulkanBuffer* depths() const;
  void set_depths(const vulkan::VulkanBuffer* depths);
  const vulkan::VulkanBuffer* compensations() const;
  void set_compensations(const vulkan::VulkanBuffer* compensations);
  const vulkan::VulkanBuffer* tile_counts() const;
  void set_tile_counts(const vulkan::VulkanBuffer* tile_counts);
  const vulkan::VulkanBuffer* visible_offsets() const;
  void set_visible_offsets(const vulkan::VulkanBuffer* visible_offsets);
  const vulkan::VulkanBuffer* sorted_splats() const;
  void set_sorted_splats(const vulkan::VulkanBuffer* sorted_splats);
  const vulkan::VulkanBuffer* sorted_depths() const;
  void set_sorted_depths(const vulkan::VulkanBuffer* sorted_depths);
  const vulkan::VulkanBuffer* sorted_indices() const;
  void set_sorted_indices(const vulkan::VulkanBuffer* sorted_indices);
  const vulkan::VulkanBuffer* sorted_compensations() const;
  void set_sorted_compensations(const vulkan::VulkanBuffer* sorted_compensations);
  const vulkan::VulkanBuffer* entry_offsets() const;
  void set_entry_offsets(const vulkan::VulkanBuffer* entry_offsets);
  const vulkan::VulkanBuffer* tile_offsets() const;
  void set_tile_offsets(const vulkan::VulkanBuffer* tile_offsets);
  vulkan::VulkanBuffer* row_counts() const;
  void set_row_counts(vulkan::VulkanBuffer* row_counts);
  const vulkan::VulkanBuffer* drawn_pages() const;
  void set_drawn_pages(const vulkan::VulkanBuffer* drawn_pages);
  std::uint32_t page_capacity() const;
  void set_page_capacity(std::uint32_t page_capacity);
  const vulkan::VulkanBuffer* device_counts() const;
  void set_device_counts(const vulkan::VulkanBuffer* device_counts);

 private:
  const vulkan::VulkanBuffer* projected_ = nullptr;
  const vulkan::VulkanBuffer* depths_ = nullptr;
  const vulkan::VulkanBuffer* compensations_ = nullptr;
  const vulkan::VulkanBuffer* tile_counts_ = nullptr;
  const vulkan::VulkanBuffer* visible_offsets_ = nullptr;
  const vulkan::VulkanBuffer* sorted_splats_ = nullptr;
  const vulkan::VulkanBuffer* sorted_depths_ = nullptr;
  const vulkan::VulkanBuffer* sorted_indices_ = nullptr;
  const vulkan::VulkanBuffer* sorted_compensations_ = nullptr;
  const vulkan::VulkanBuffer* entry_offsets_ = nullptr;
  const vulkan::VulkanBuffer* tile_offsets_ = nullptr;
  vulkan::VulkanBuffer* row_counts_ = nullptr;
  const vulkan::VulkanBuffer* drawn_pages_ = nullptr;
  std::uint32_t page_capacity_ = 0;
  const vulkan::VulkanBuffer* device_counts_ = nullptr;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_SORT_BUFFERS_H_

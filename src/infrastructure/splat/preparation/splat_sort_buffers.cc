#include "infrastructure/splat/preparation/splat_sort_buffers.h"

namespace phase::infrastructure::splat {

const vulkan::VulkanBuffer* SplatSortBuffers::projected() const {
  return projected_;
}

void SplatSortBuffers::set_projected(const vulkan::VulkanBuffer* projected) {
  projected_ = projected;
}

const vulkan::VulkanBuffer* SplatSortBuffers::depths() const {
  return depths_;
}

void SplatSortBuffers::set_depths(const vulkan::VulkanBuffer* depths) {
  depths_ = depths;
}

const vulkan::VulkanBuffer* SplatSortBuffers::compensations() const {
  return compensations_;
}

void SplatSortBuffers::set_compensations(const vulkan::VulkanBuffer* compensations) {
  compensations_ = compensations;
}

const vulkan::VulkanBuffer* SplatSortBuffers::tile_counts() const {
  return tile_counts_;
}

void SplatSortBuffers::set_tile_counts(const vulkan::VulkanBuffer* tile_counts) {
  tile_counts_ = tile_counts;
}

const vulkan::VulkanBuffer* SplatSortBuffers::visible_offsets() const {
  return visible_offsets_;
}

void SplatSortBuffers::set_visible_offsets(const vulkan::VulkanBuffer* visible_offsets) {
  visible_offsets_ = visible_offsets;
}

const vulkan::VulkanBuffer* SplatSortBuffers::sorted_splats() const {
  return sorted_splats_;
}

void SplatSortBuffers::set_sorted_splats(const vulkan::VulkanBuffer* sorted_splats) {
  sorted_splats_ = sorted_splats;
}

const vulkan::VulkanBuffer* SplatSortBuffers::sorted_depths() const {
  return sorted_depths_;
}

void SplatSortBuffers::set_sorted_depths(const vulkan::VulkanBuffer* sorted_depths) {
  sorted_depths_ = sorted_depths;
}

const vulkan::VulkanBuffer* SplatSortBuffers::sorted_indices() const {
  return sorted_indices_;
}

void SplatSortBuffers::set_sorted_indices(const vulkan::VulkanBuffer* sorted_indices) {
  sorted_indices_ = sorted_indices;
}

const vulkan::VulkanBuffer* SplatSortBuffers::sorted_compensations() const {
  return sorted_compensations_;
}

void SplatSortBuffers::set_sorted_compensations(const vulkan::VulkanBuffer* sorted_compensations) {
  sorted_compensations_ = sorted_compensations;
}

const vulkan::VulkanBuffer* SplatSortBuffers::entry_offsets() const {
  return entry_offsets_;
}

void SplatSortBuffers::set_entry_offsets(const vulkan::VulkanBuffer* entry_offsets) {
  entry_offsets_ = entry_offsets;
}

const vulkan::VulkanBuffer* SplatSortBuffers::tile_offsets() const {
  return tile_offsets_;
}

void SplatSortBuffers::set_tile_offsets(const vulkan::VulkanBuffer* tile_offsets) {
  tile_offsets_ = tile_offsets;
}

vulkan::VulkanBuffer* SplatSortBuffers::row_counts() const {
  return row_counts_;
}

void SplatSortBuffers::set_row_counts(vulkan::VulkanBuffer* row_counts) {
  row_counts_ = row_counts;
}

const vulkan::VulkanBuffer* SplatSortBuffers::drawn_pages() const {
  return drawn_pages_;
}

void SplatSortBuffers::set_drawn_pages(const vulkan::VulkanBuffer* drawn_pages) {
  drawn_pages_ = drawn_pages;
}

std::uint32_t SplatSortBuffers::page_capacity() const {
  return page_capacity_;
}

void SplatSortBuffers::set_page_capacity(std::uint32_t page_capacity) {
  page_capacity_ = page_capacity;
}

const vulkan::VulkanBuffer* SplatSortBuffers::device_counts() const {
  return device_counts_;
}

void SplatSortBuffers::set_device_counts(const vulkan::VulkanBuffer* device_counts) {
  device_counts_ = device_counts;
}

}  // namespace phase::infrastructure::splat

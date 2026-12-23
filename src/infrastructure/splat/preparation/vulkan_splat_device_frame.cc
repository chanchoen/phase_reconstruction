#include "infrastructure/splat/preparation/vulkan_splat_device_frame.h"

namespace phase::infrastructure::splat {

const vulkan::VulkanBuffer* VulkanSplatDeviceFrame::sorted_splats() const {
  return sorted_splats_;
}

void VulkanSplatDeviceFrame::set_sorted_splats(const vulkan::VulkanBuffer* sorted_splats) {
  sorted_splats_ = sorted_splats;
}

const vulkan::VulkanBuffer* VulkanSplatDeviceFrame::sorted_depths() const {
  return sorted_depths_;
}

void VulkanSplatDeviceFrame::set_sorted_depths(const vulkan::VulkanBuffer* sorted_depths) {
  sorted_depths_ = sorted_depths;
}

const vulkan::VulkanBuffer* VulkanSplatDeviceFrame::tile_offsets() const {
  return tile_offsets_;
}

void VulkanSplatDeviceFrame::set_tile_offsets(const vulkan::VulkanBuffer* tile_offsets) {
  tile_offsets_ = tile_offsets;
}

const vulkan::VulkanBuffer* VulkanSplatDeviceFrame::tile_splats() const {
  return tile_splats_;
}

void VulkanSplatDeviceFrame::set_tile_splats(const vulkan::VulkanBuffer* tile_splats) {
  tile_splats_ = tile_splats;
}

const vulkan::VulkanBuffer* VulkanSplatDeviceFrame::tile_positions() const {
  return tile_positions_;
}

void VulkanSplatDeviceFrame::set_tile_positions(const vulkan::VulkanBuffer* tile_positions) {
  tile_positions_ = tile_positions;
}

const vulkan::VulkanBuffer* VulkanSplatDeviceFrame::entry_offsets() const {
  return entry_offsets_;
}

void VulkanSplatDeviceFrame::set_entry_offsets(const vulkan::VulkanBuffer* entry_offsets) {
  entry_offsets_ = entry_offsets;
}

const vulkan::VulkanBuffer* VulkanSplatDeviceFrame::sorted_indices() const {
  return sorted_indices_;
}

void VulkanSplatDeviceFrame::set_sorted_indices(const vulkan::VulkanBuffer* sorted_indices) {
  sorted_indices_ = sorted_indices;
}

const vulkan::VulkanBuffer* VulkanSplatDeviceFrame::sorted_compensations() const {
  return sorted_compensations_;
}

void VulkanSplatDeviceFrame::set_sorted_compensations(
    const vulkan::VulkanBuffer* sorted_compensations) {
  sorted_compensations_ = sorted_compensations;
}

const vulkan::VulkanBuffer* VulkanSplatDeviceFrame::device_counts() const {
  return device_counts_;
}

void VulkanSplatDeviceFrame::set_device_counts(const vulkan::VulkanBuffer* device_counts) {
  device_counts_ = device_counts;
}

int VulkanSplatDeviceFrame::image_width() const {
  return image_width_;
}

void VulkanSplatDeviceFrame::set_image_width(int image_width) {
  image_width_ = image_width;
}

int VulkanSplatDeviceFrame::image_height() const {
  return image_height_;
}

void VulkanSplatDeviceFrame::set_image_height(int image_height) {
  image_height_ = image_height;
}

int VulkanSplatDeviceFrame::splat_count() const {
  return splat_count_;
}

void VulkanSplatDeviceFrame::set_splat_count(int splat_count) {
  splat_count_ = splat_count;
}

int VulkanSplatDeviceFrame::tile_size() const {
  return tile_size_;
}

void VulkanSplatDeviceFrame::set_tile_size(int tile_size) {
  tile_size_ = tile_size;
}

int VulkanSplatDeviceFrame::tile_count_x() const {
  return tile_count_x_;
}

void VulkanSplatDeviceFrame::set_tile_count_x(int tile_count_x) {
  tile_count_x_ = tile_count_x;
}

int VulkanSplatDeviceFrame::tile_count_y() const {
  return tile_count_y_;
}

void VulkanSplatDeviceFrame::set_tile_count_y(int tile_count_y) {
  tile_count_y_ = tile_count_y;
}

int VulkanSplatDeviceFrame::tile_entry_count() const {
  return tile_entry_count_;
}

void VulkanSplatDeviceFrame::set_tile_entry_count(int tile_entry_count) {
  tile_entry_count_ = tile_entry_count;
}

int VulkanSplatDeviceFrame::band_row_begin() const {
  return band_row_begin_;
}

void VulkanSplatDeviceFrame::set_band_row_begin(int band_row_begin) {
  band_row_begin_ = band_row_begin;
}

int VulkanSplatDeviceFrame::band_row_end() const {
  return band_row_end_;
}

void VulkanSplatDeviceFrame::set_band_row_end(int band_row_end) {
  band_row_end_ = band_row_end;
}

}  // namespace phase::infrastructure::splat

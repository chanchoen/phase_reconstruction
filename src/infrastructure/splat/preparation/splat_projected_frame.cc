#include "infrastructure/splat/preparation/splat_projected_frame.h"

namespace phase::infrastructure::splat {

bool SplatProjectedFrame::is_projected() const {
  return is_projected_;
}

void SplatProjectedFrame::set_is_projected(bool is_projected) {
  is_projected_ = is_projected;
}

std::size_t SplatProjectedFrame::count() const {
  return count_;
}

void SplatProjectedFrame::set_count(std::size_t count) {
  count_ = count;
}

std::size_t SplatProjectedFrame::visible_count() const {
  return visible_count_;
}

void SplatProjectedFrame::set_visible_count(std::size_t visible_count) {
  visible_count_ = visible_count;
}

std::size_t SplatProjectedFrame::entry_count() const {
  return entry_count_;
}

void SplatProjectedFrame::set_entry_count(std::size_t entry_count) {
  entry_count_ = entry_count;
}

std::size_t SplatProjectedFrame::tile_count() const {
  return tile_count_;
}

void SplatProjectedFrame::set_tile_count(std::size_t tile_count) {
  tile_count_ = tile_count;
}

int SplatProjectedFrame::tile_size() const {
  return tile_size_;
}

void SplatProjectedFrame::set_tile_size(int tile_size) {
  tile_size_ = tile_size;
}

int SplatProjectedFrame::tile_count_x() const {
  return tile_count_x_;
}

void SplatProjectedFrame::set_tile_count_x(int tile_count_x) {
  tile_count_x_ = tile_count_x;
}

int SplatProjectedFrame::tile_count_y() const {
  return tile_count_y_;
}

void SplatProjectedFrame::set_tile_count_y(int tile_count_y) {
  tile_count_y_ = tile_count_y;
}

int SplatProjectedFrame::image_width() const {
  return image_width_;
}

void SplatProjectedFrame::set_image_width(int image_width) {
  image_width_ = image_width;
}

int SplatProjectedFrame::image_height() const {
  return image_height_;
}

void SplatProjectedFrame::set_image_height(int image_height) {
  image_height_ = image_height;
}

std::int32_t SplatProjectedFrame::cull_tiles() const {
  return cull_tiles_;
}

void SplatProjectedFrame::set_cull_tiles(std::int32_t cull_tiles) {
  cull_tiles_ = cull_tiles;
}

float SplatProjectedFrame::min_alpha() const {
  return min_alpha_;
}

void SplatProjectedFrame::set_min_alpha(float min_alpha) {
  min_alpha_ = min_alpha;
}

std::int32_t SplatProjectedFrame::page_capacity() const {
  return page_capacity_;
}

void SplatProjectedFrame::set_page_capacity(std::int32_t page_capacity) {
  page_capacity_ = page_capacity;
}

}  // namespace phase::infrastructure::splat

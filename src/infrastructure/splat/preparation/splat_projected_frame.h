#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PROJECTED_FRAME_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PROJECTED_FRAME_H_

#include <cstddef>
#include <cstdint>

namespace phase::infrastructure::splat {

class SplatProjectedFrame {
 public:
  bool is_projected() const;
  void set_is_projected(bool is_projected);
  std::size_t count() const;
  void set_count(std::size_t count);
  std::size_t visible_count() const;
  void set_visible_count(std::size_t visible_count);
  std::size_t entry_count() const;
  void set_entry_count(std::size_t entry_count);
  std::size_t tile_count() const;
  void set_tile_count(std::size_t tile_count);
  int tile_size() const;
  void set_tile_size(int tile_size);
  int tile_count_x() const;
  void set_tile_count_x(int tile_count_x);
  int tile_count_y() const;
  void set_tile_count_y(int tile_count_y);
  int image_width() const;
  void set_image_width(int image_width);
  int image_height() const;
  void set_image_height(int image_height);
  std::int32_t cull_tiles() const;
  void set_cull_tiles(std::int32_t cull_tiles);
  float min_alpha() const;
  void set_min_alpha(float min_alpha);
  std::int32_t page_capacity() const;
  void set_page_capacity(std::int32_t page_capacity);

 private:
  bool is_projected_ = false;
  std::size_t count_ = 0;
  std::size_t visible_count_ = 0;
  std::size_t entry_count_ = 0;
  std::size_t tile_count_ = 0;
  int tile_size_ = 0;
  int tile_count_x_ = 0;
  int tile_count_y_ = 0;
  int image_width_ = 0;
  int image_height_ = 0;
  std::int32_t cull_tiles_ = 0;
  float min_alpha_ = 0.0f;
  std::int32_t page_capacity_ = 0;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PROJECTED_FRAME_H_

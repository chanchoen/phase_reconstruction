#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PROJECTION_PARAMETER_CALCULATOR_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PROJECTION_PARAMETER_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_preparation_kernels.h"

namespace phase::infrastructure::splat {

class SplatTileGrid {
 public:
  int tile_size() const;
  void set_tile_size(int tile_size);
  int tile_count_x() const;
  void set_tile_count_x(int tile_count_x);
  int tile_count_y() const;
  void set_tile_count_y(int tile_count_y);
  std::size_t tile_count() const;
  void set_tile_count(std::size_t tile_count);

 private:
  int tile_size_ = 0;
  int tile_count_x_ = 0;
  int tile_count_y_ = 0;
  std::size_t tile_count_ = 0;
};

class SplatProjectionSetup {
 public:
  int gaussian_count() const;
  void set_gaussian_count(int gaussian_count);
  int sh_degree() const;
  void set_sh_degree(int sh_degree);
  int sh_column_count() const;
  void set_sh_column_count(int sh_column_count);
  const SplatTileGrid& tile_grid() const;
  SplatTileGrid& tile_grid();
  void set_tile_grid(const SplatTileGrid& tile_grid);
  bool is_tile_culling() const;
  void set_is_tile_culling(bool is_tile_culling);
  bool is_subgroup_per_gaussian() const;
  void set_is_subgroup_per_gaussian(bool is_subgroup_per_gaussian);

 private:
  int gaussian_count_ = 0;
  int sh_degree_ = 0;
  int sh_column_count_ = 0;
  SplatTileGrid tile_grid_;
  bool is_tile_culling_ = false;
  bool is_subgroup_per_gaussian_ = false;
};

class SplatProjectionCounts {
 public:
  std::size_t visible_count() const;
  void set_visible_count(std::size_t visible_count);
  std::size_t entry_count() const;
  void set_entry_count(std::size_t entry_count);

 private:
  std::size_t visible_count_ = 0;
  std::size_t entry_count_ = 0;
};

class SplatProjectionParameterCalculator {
 public:
  static SplatTileGrid CalculateTileGrid(int image_width, int image_height);
  static VulkanPreprocessingParameters CalculateParameters(
      const domain::frame::PinholeCamera& camera, const domain::splat::RenderSettings& settings,
      const SplatProjectionSetup& setup);

 private:
  static void ApplyCameraPose(const domain::frame::PinholeCamera& camera,
                              VulkanPreprocessingParameters* parameters);
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PROJECTION_PARAMETER_CALCULATOR_H_

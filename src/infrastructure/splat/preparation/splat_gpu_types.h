#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_GPU_TYPES_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_GPU_TYPES_H_

#include <cstdint>
#include <vector>

namespace phase::infrastructure::splat {

struct GpuSplat {
  float mean_x;
  float mean_y;
  float conic_a;
  float conic_b;
  float conic_c;
  float opacity;
  float color_red;
  float color_green;
  float color_blue;
  std::int32_t pixel_min_x;
  std::int32_t pixel_min_y;
  std::int32_t pixel_max_x;
  std::int32_t pixel_max_y;
  std::int32_t tile_min_x;
  std::int32_t tile_min_y;
  std::int32_t tile_max_x;
  std::int32_t tile_max_y;
};
static_assert(sizeof(GpuSplat) == 17 * 4, "GpuSplat must match the GLSL struct layout.");

struct GpuCompositingParameters {
  std::int32_t image_width;
  std::int32_t image_height;
  std::int32_t splat_count;
  std::int32_t tile_size;
  std::int32_t tile_count_x;
  float min_alpha;
  float max_alpha;
  float transmittance_epsilon;
  float background_red;
  float background_green;
  float background_blue;
};
static_assert(sizeof(GpuCompositingParameters) == 11 * 4,
              "GpuCompositingParameters must match the GLSL struct layout.");

struct GpuSplatContribution {
  std::int32_t sorted_index;
  float transmittance;
  float color_red;
  float color_green;
  float color_blue;
  float opacity;
  float conic_a;
  float conic_b;
  float conic_c;
  float mean_x;
  float mean_y;
};
static_assert(sizeof(GpuSplatContribution) == 11 * 4,
              "GpuSplatContribution must match the GLSL struct layout.");

struct GpuSplatScreenGradient {
  float mean_x;
  float mean_y;
  float conic_a;
  float conic_b;
  float conic_c;
  float opacity;
  float color_red;
  float color_green;
  float color_blue;
};
static_assert(sizeof(GpuSplatScreenGradient) == 9 * 4,
              "GpuSplatScreenGradient must match the GLSL struct layout.");

struct GpuBackwardBand {
  std::int32_t tile_row_begin;
  std::int32_t tile_row_end;
  std::int32_t entry_begin;
  std::int32_t entry_end;
  std::int32_t offset_base;
};
static_assert(sizeof(GpuBackwardBand) == 5 * 4,
              "GpuBackwardBand must match the GLSL struct layout.");

struct SplatCompositingInput {
  std::vector<GpuSplat> sorted_splats;
  std::vector<std::int32_t> gaussian_indices;
  std::vector<float> opacity_compensations;
};

struct SplatTileLists {
  int tile_size = 0;
  int tile_count_x = 0;
  int tile_count_y = 0;
  std::vector<std::int32_t> tile_offsets;
  std::vector<std::int32_t> tile_splats;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_GPU_TYPES_H_

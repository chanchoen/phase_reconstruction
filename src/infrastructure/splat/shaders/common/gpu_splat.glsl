#ifndef COMMON_GPU_SPLAT_GLSL_
#define COMMON_GPU_SPLAT_GLSL_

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
  int pixel_min_x;
  int pixel_min_y;
  int pixel_max_x;
  int pixel_max_y;
  int tile_min_x;
  int tile_min_y;
  int tile_max_x;
  int tile_max_y;
};

#endif

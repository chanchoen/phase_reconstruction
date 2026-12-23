#ifndef SPLAT_RASTER_SPLAT_SCREEN_GRADIENT_GLSL_
#define SPLAT_RASTER_SPLAT_SCREEN_GRADIENT_GLSL_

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

#endif

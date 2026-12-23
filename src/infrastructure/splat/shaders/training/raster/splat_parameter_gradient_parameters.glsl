#ifndef SPLAT_RASTER_SPLAT_PARAMETER_GRADIENT_PARAMETERS_GLSL_
#define SPLAT_RASTER_SPLAT_PARAMETER_GRADIENT_PARAMETERS_GLSL_

struct SplatParameterGradientParameters {
  int gaussian_count;
  int splat_count;
  int sh_degree;
  int sh_column_count;
  int image_width;
  int image_height;
  int has_smoothing;
  float fx;
  float fy;
  float cx;
  float cy;
  float frustum_margin;
  float dilation;
  float rotation[9];
  float translation[3];
  float camera_center[3];
};

#endif

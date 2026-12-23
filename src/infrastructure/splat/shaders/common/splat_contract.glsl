#include "common/gpu_splat.glsl"

struct GpuCompositingParameters {
  int image_width;
  int image_height;
  int splat_count;
  int tile_size;
  int tile_count_x;
  float min_alpha;
  float max_alpha;
  float transmittance_epsilon;
  float background_red;
  float background_green;
  float background_blue;
};

struct PixelAccumulator {
  float red;
  float green;
  float blue;
  float transmittance;
};

struct SplatPixelAlpha {
  float offset_x;
  float offset_y;
  float falloff;
  float alpha;
  bool is_clamped;
  bool is_contributing;
};

SplatPixelAlpha EvaluateSplatPixelAlpha(GpuSplat splat, int x, int y, float center_x,
                                        float center_y, GpuCompositingParameters parameters) {
  SplatPixelAlpha result = SplatPixelAlpha(0.0, 0.0, 0.0, 0.0, false, false);
  if (x < splat.pixel_min_x || x >= splat.pixel_max_x || y < splat.pixel_min_y ||
      y >= splat.pixel_max_y) {
    return result;
  }
  precise float dx = center_x - splat.mean_x;
  precise float dy = center_y - splat.mean_y;
  precise float exponent =
      splat.conic_a * dx * dx + 2.0 * splat.conic_b * dx * dy + splat.conic_c * dy * dy;
  result.offset_x = dx;
  result.offset_y = dy;
  precise float falloff = exp(-0.5 * exponent);
  result.falloff = falloff;
  precise float unclamped_alpha = splat.opacity * falloff;
  result.is_clamped = unclamped_alpha > parameters.max_alpha;
  result.alpha = result.is_clamped ? parameters.max_alpha : unclamped_alpha;
  result.is_contributing = result.alpha >= parameters.min_alpha;
  return result;
}

bool CompositeSplat(inout PixelAccumulator accumulator, GpuSplat splat, int x, int y,
                    float center_x, float center_y, GpuCompositingParameters parameters) {
  const SplatPixelAlpha pixel_alpha =
      EvaluateSplatPixelAlpha(splat, x, y, center_x, center_y, parameters);
  if (!pixel_alpha.is_contributing) {
    return false;
  }
  const float alpha = pixel_alpha.alpha;
  precise float weight = accumulator.transmittance * alpha;
  precise float red = accumulator.red + weight * splat.color_red;
  precise float green = accumulator.green + weight * splat.color_green;
  precise float blue = accumulator.blue + weight * splat.color_blue;
  precise float transmittance = accumulator.transmittance * (1.0 - alpha);
  accumulator.red = red;
  accumulator.green = green;
  accumulator.blue = blue;
  accumulator.transmittance = transmittance;
  return accumulator.transmittance < parameters.transmittance_epsilon;
}

const float kMedianTransmittance = 0.5;

bool IsMedianCrossing(float transmittance, float next_transmittance) {
  return transmittance >= kMedianTransmittance && next_transmittance < kMedianTransmittance;
}

#include "common/correctly_rounded.glsl"
#include "training/raster/splat_screen_gradient.glsl"

struct GpuSplatContribution {
  int sorted_index;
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

struct GpuBackwardBand {
  int tile_row_begin;
  int tile_row_end;
  int entry_begin;
  int entry_end;
  int offset_base;
};

struct ContributionTerms {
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

int PixelTile(int x, int y, GpuCompositingParameters parameters) {
  return (y / parameters.tile_size) * parameters.tile_count_x + x / parameters.tile_size;
}

void AccumulateFrontToBack(inout PixelAccumulator accumulator, GpuSplat splat, float alpha) {
  precise float weight = accumulator.transmittance * alpha;
  precise float red = accumulator.red + weight * splat.color_red;
  precise float green = accumulator.green + weight * splat.color_green;
  precise float blue = accumulator.blue + weight * splat.color_blue;
  precise float transmittance = accumulator.transmittance * (1.0 - alpha);
  accumulator.red = red;
  accumulator.green = green;
  accumulator.blue = blue;
  accumulator.transmittance = transmittance;
}

float BackgroundGradientDot(vec4 gradient, GpuCompositingParameters parameters) {
  precise float dot_value = gradient.x * parameters.background_red +
                            gradient.y * parameters.background_green +
                            gradient.z * parameters.background_blue - gradient.w;
  return dot_value;
}

ContributionTerms EvaluateContributionTerms(GpuSplat splat, SplatPixelAlpha pixel_alpha,
                                            float transmittance_front, PixelAccumulator through,
                                            vec4 gradient, vec4 final_state) {
  const float alpha = pixel_alpha.alpha;
  ContributionTerms terms =
      ContributionTerms(0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);

  precise float weight = transmittance_front * alpha;
  precise float color_red = weight * gradient.x;
  precise float color_green = weight * gradient.y;
  precise float color_blue = weight * gradient.z;
  terms.color_red = color_red;
  terms.color_green = color_green;
  terms.color_blue = color_blue;
  if (pixel_alpha.is_clamped) {
    return terms;
  }

  precise float own_dot = gradient.x * splat.color_red + gradient.y * splat.color_green +
                          gradient.z * splat.color_blue;
  precise float residual_dot = gradient.x * (final_state.x - through.red) +
                               gradient.y * (final_state.y - through.green) +
                               gradient.z * (final_state.z - through.blue);
  precise float behind = residual_dot + final_state.w;
  precise float alpha_value_gradient = transmittance_front * own_dot - behind / (1.0 - alpha);
  const float dx = pixel_alpha.offset_x;
  const float dy = pixel_alpha.offset_y;
  precise float opacity = alpha_value_gradient * pixel_alpha.falloff;
  precise float exponent_gradient = -0.5 * alpha_value_gradient * alpha;
  precise float conic_a = exponent_gradient * (dx * dx);
  precise float conic_b = exponent_gradient * (2.0 * dx * dy);
  precise float conic_c = exponent_gradient * (dy * dy);
  precise float mean_scale = 2.0 * exponent_gradient;
  precise float mean_x = mean_scale * (splat.conic_a * dx + splat.conic_b * dy);
  precise float mean_y = mean_scale * (splat.conic_b * dx + splat.conic_c * dy);
  terms.opacity = opacity;
  terms.conic_a = conic_a;
  terms.conic_b = conic_b;
  terms.conic_c = conic_c;
  terms.mean_x = mean_x;
  terms.mean_y = mean_y;
  return terms;
}


float EvaluateRemovalCost(GpuSplat splat, float alpha, float transmittance_front,
                          PixelAccumulator through, vec3 final_color, float final_transmittance,
                          GpuCompositingParameters parameters) {
  const vec3 through_color = vec3(through.red, through.green, through.blue);
  const vec3 splat_color = vec3(splat.color_red, splat.color_green, splat.color_blue);
  const vec3 background =
      vec3(parameters.background_red, parameters.background_green, parameters.background_blue);
  const vec3 behind = final_color + final_transmittance * background - through_color;
  const vec3 change =
      (alpha / (1.0 - alpha)) * behind - (transmittance_front * alpha) * splat_color;
  return dot(change, change);
}

#ifndef SPLAT_PREPARATION_TILE_CULLING_GLSL_
#define SPLAT_PREPARATION_TILE_CULLING_GLSL_

#include "common/correctly_rounded.glsl"
#include "preparation/preparation_types.glsl"

struct TileCullingReciprocals {
  float conic_a;
  float conic_c;
};

float RefinedReciprocal(float denominator) {
  precise float reciprocal = 1.0 / denominator;
  precise float reciprocal_error = fma(-denominator, reciprocal, 1.0);
  precise float refined_reciprocal = fma(reciprocal_error, reciprocal, reciprocal);
  return refined_reciprocal;
}

TileCullingReciprocals TileCullingReciprocalsOf(GpuSplat splat) {
  return TileCullingReciprocals(RefinedReciprocal(splat.conic_a), RefinedReciprocal(splat.conic_c));
}

float DivideRnWithReciprocal(float numerator, float denominator, float refined_reciprocal) {
  precise float quotient = numerator / denominator;
  if (!IsInRefinableRange(numerator) || !IsInRefinableRange(denominator) ||
      !IsInRefinableRange(quotient)) {
    return quotient;
  }
  precise float remainder = fma(-denominator, quotient, numerator);
  precise float result = fma(remainder, refined_reciprocal, quotient);
  return result;
}

float MinimumOverBox(float a, float b, float c, TileCullingReciprocals reciprocals, float x0,
                     float x1, float y0, float y1) {
  if (x0 <= 0.0 && 0.0 <= x1 && y0 <= 0.0 && 0.0 <= y1) {
    return 0.0;
  }
  precise float minimum = uintBitsToFloat(0x7f800000u);
  const float xs[2] = float[2](x0, x1);
  const float ys[2] = float[2](y0, y1);
  for (int edge = 0; edge < 2; ++edge) {
    const float x = xs[edge];
    precise float y_vertex = DivideRnWithReciprocal(-b * x, c, reciprocals.conic_c);
    const float y = clamp(y_vertex, y0, y1);
    precise float value_on_x = a * x * x + 2.0 * b * x * y + c * y * y;
    minimum = min(minimum, value_on_x);
    const float y_edge = ys[edge];
    precise float x_vertex = DivideRnWithReciprocal(-b * y_edge, a, reciprocals.conic_a);
    const float x_on_edge = clamp(x_vertex, x0, x1);
    precise float value_on_y =
        a * x_on_edge * x_on_edge + 2.0 * b * x_on_edge * y_edge + c * y_edge * y_edge;
    minimum = min(minimum, value_on_y);
  }
  return minimum;
}

bool IsTileContributing(GpuSplat splat, TileCullingReciprocals reciprocals, int tile_x, int tile_y,
                        int tile_size, float min_alpha) {
  const int pixel_x0 = max(tile_x * tile_size, splat.pixel_min_x);
  const int pixel_x1 = min((tile_x + 1) * tile_size, splat.pixel_max_x);
  const int pixel_y0 = max(tile_y * tile_size, splat.pixel_min_y);
  const int pixel_y1 = min((tile_y + 1) * tile_size, splat.pixel_max_y);
  if (pixel_x0 >= pixel_x1 || pixel_y0 >= pixel_y1) {
    return false;
  }
  precise float x0 = float(pixel_x0) + 0.5 - splat.mean_x;
  precise float x1 = float(pixel_x1 - 1) + 0.5 - splat.mean_x;
  precise float y0 = float(pixel_y0) + 0.5 - splat.mean_y;
  precise float y1 = float(pixel_y1 - 1) + 0.5 - splat.mean_y;
  precise float minimum =
      MinimumOverBox(splat.conic_a, splat.conic_b, splat.conic_c, reciprocals, x0, x1, y0, y1);
  const float reach_x = max(abs(x0), abs(x1));
  const float reach_y = max(abs(y0), abs(y1));
  precise float magnitude = abs(splat.conic_a) * reach_x * reach_x +
                            2.0 * abs(splat.conic_b) * reach_x * reach_y +
                            abs(splat.conic_c) * reach_y * reach_y;
  precise float lowered = minimum - 1e-4 * magnitude - 1e-4;
  const float lower = max(lowered, 0.0);
  precise float exponent = -0.5 * lower;
  precise float reached_alpha = splat.opacity * exp(exponent);
  precise float alpha_threshold = 0.999 * min_alpha;
  return !(reached_alpha < alpha_threshold);
}

uint CountTiles(GpuSplat splat, bool is_culling, int tile_size, float min_alpha) {
  if (!is_culling) {
    return uint(splat.tile_max_x - splat.tile_min_x) * uint(splat.tile_max_y - splat.tile_min_y);
  }
  precise float alpha_threshold = 0.999 * min_alpha;
  if (splat.opacity < alpha_threshold) {
    return 0u;
  }
  const TileCullingReciprocals reciprocals = TileCullingReciprocalsOf(splat);
  uint count = 0u;
  for (int tile_y = splat.tile_min_y; tile_y < splat.tile_max_y; ++tile_y) {
    for (int tile_x = splat.tile_min_x; tile_x < splat.tile_max_x; ++tile_x) {
      count += IsTileContributing(splat, reciprocals, tile_x, tile_y, tile_size, min_alpha) ? 1u
                                                                                           : 0u;
    }
  }
  return count;
}

uint CountTilesInRows(GpuSplat splat, int row_begin, int row_end, GpuTileParameters parameters) {
  const int first_row = max(splat.tile_min_y, row_begin);
  const int last_row = min(splat.tile_max_y, row_end);
  if (first_row >= last_row) {
    return 0u;
  }
  if (parameters.cull_tiles == 0) {
    return uint(last_row - first_row) * uint(splat.tile_max_x - splat.tile_min_x);
  }
  const TileCullingReciprocals reciprocals = TileCullingReciprocalsOf(splat);
  uint count = 0u;
  for (int tile_y = first_row; tile_y < last_row; ++tile_y) {
    for (int tile_x = splat.tile_min_x; tile_x < splat.tile_max_x; ++tile_x) {
      count += IsTileContributing(splat, reciprocals, tile_x, tile_y, parameters.tile_size,
                                  parameters.min_alpha)
                   ? 1u
                   : 0u;
    }
  }
  return count;
}

#endif

#ifndef SPLAT_PREPARATION_COOPERATIVE_TILES_GLSL_
#define SPLAT_PREPARATION_COOPERATIVE_TILES_GLSL_

#include "preparation/tile_culling.glsl"

const uint kCooperativeTileMinimum = 64u;

uint TileRectangleArea(GpuSplat splat, int row_begin, int row_end) {
  const int first_row = max(splat.tile_min_y, row_begin);
  const int last_row = min(splat.tile_max_y, row_end);
  if (first_row >= last_row || splat.tile_min_x >= splat.tile_max_x) {
    return 0u;
  }
  return uint(last_row - first_row) * uint(splat.tile_max_x - splat.tile_min_x);
}

GpuSplat ShuffleSplat(GpuSplat splat, uint lane) {
  return GpuSplat(subgroupShuffle(splat.mean_x, lane), subgroupShuffle(splat.mean_y, lane),
                  subgroupShuffle(splat.conic_a, lane), subgroupShuffle(splat.conic_b, lane),
                  subgroupShuffle(splat.conic_c, lane), subgroupShuffle(splat.opacity, lane),
                  subgroupShuffle(splat.color_red, lane), subgroupShuffle(splat.color_green, lane),
                  subgroupShuffle(splat.color_blue, lane), subgroupShuffle(splat.pixel_min_x, lane),
                  subgroupShuffle(splat.pixel_min_y, lane), subgroupShuffle(splat.pixel_max_x, lane),
                  subgroupShuffle(splat.pixel_max_y, lane), subgroupShuffle(splat.tile_min_x, lane),
                  subgroupShuffle(splat.tile_min_y, lane), subgroupShuffle(splat.tile_max_x, lane),
                  subgroupShuffle(splat.tile_max_y, lane));
}

void ClearLane(inout uvec4 lanes, uint lane) {
  lanes[lane / 32u] &= ~(1u << (lane % 32u));
}

uint CountTilesInSubgroup(GpuSplat splat, bool is_culling, int tile_size, float min_alpha) {
  const uint area = TileRectangleArea(splat, splat.tile_min_y, splat.tile_max_y);
  if (!is_culling) {
    return area;
  }
  precise float alpha_threshold = 0.999 * min_alpha;
  if (splat.opacity < alpha_threshold) {
    return 0u;
  }
  const uint width = uint(splat.tile_max_x - splat.tile_min_x);
  const TileCullingReciprocals reciprocals = TileCullingReciprocalsOf(splat);
  uint count = 0u;
  for (uint tile = gl_SubgroupInvocationID; tile < area; tile += gl_SubgroupSize) {
    const int tile_x = splat.tile_min_x + int(tile % width);
    const int tile_y = splat.tile_min_y + int(tile / width);
    count += IsTileContributing(splat, reciprocals, tile_x, tile_y, tile_size, min_alpha) ? 1u
                                                                                         : 0u;
  }
  return subgroupAdd(count);
}

uint CountTilesCooperatively(GpuSplat splat, bool is_cooperative, int tile_size, float min_alpha) {
  uint own_count = 0u;
  uvec4 pending = subgroupBallot(is_cooperative);
  while (any(notEqual(pending, uvec4(0u)))) {
    const uint owner = subgroupBallotFindLSB(pending);
    const uint total = CountTilesInSubgroup(ShuffleSplat(splat, owner), true, tile_size, min_alpha);
    if (gl_SubgroupInvocationID == owner) {
      own_count = total;
    }
    ClearLane(pending, owner);
  }
  return own_count;
}

#endif

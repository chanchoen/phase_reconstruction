#ifndef SPLAT_PREPARATION_PREPARATION_TYPES_GLSL_
#define SPLAT_PREPARATION_PREPARATION_TYPES_GLSL_

#include "common/splat_contract.glsl"

const uint kThreadgroupSize = 256u;
const uint kItemsPerThread = 4u;
const uint kBlockSize = 1024u;
const uint kRadixBinCount = 256u;

struct GpuScanParameters {
  uint count;
  uint has_block_offsets;
};

struct GpuRadixParameters {
  uint count;
  uint shift;
  uint block_count;
  uint count_slot;
};

struct GpuTileParameters {
  uint splat_count;
  uint entry_count;
  uint tile_count;
  int tile_count_x;
  int tile_size;
  int cull_tiles;
  float min_alpha;
  int band_row_begin;
  int band_row_end;
  int subgroup_per_splat;
};

bool IsFinite(float value) {
  return (floatBitsToUint(value) & 0x7f800000u) != 0x7f800000u;
}

#endif

#ifndef SPLAT_RASTER_SPLAT_TILE_ENTRY_GRADIENTS_PER_CHUNK_SUBGROUP_GLSL_
#define SPLAT_RASTER_SPLAT_TILE_ENTRY_GRADIENTS_PER_CHUNK_SUBGROUP_GLSL_

#include "common/correctly_rounded.glsl"
#include "common/splat_contract.glsl"
#include "training/raster/splat_backward_contract.glsl"

#include "training/raster/backward_chunk.glsl"

const int kLanes = 32;
const int kChunksPerGroup = 2;
const int kBlockWidth = 8;
const int kBlockHeight = kLanes / kBlockWidth;
const int kBlocksX = kTileSize / kBlockWidth;
const int kBlocks = kTilePixels / kLanes;
const int kTermCount = 9;

layout(local_size_x = kLanes * kChunksPerGroup, local_size_y = 1, local_size_z = 1) in;

layout(std430, set = 0, binding = 0) readonly buffer SplatBuffer {
  GpuSplat splats[];
};
layout(std430, set = 0, binding = 1) readonly buffer TileOffsetBuffer {
  int tile_offsets[];
};
layout(std430, set = 0, binding = 2) readonly buffer TileSplatBuffer {
  int tile_splats[];
};
layout(std430, set = 0, binding = 3) readonly buffer ImageGradientBuffer {
  float image_gradient[];
};
layout(std430, set = 0, binding = 4) readonly buffer CheckpointBuffer {
  vec4 checkpoints[];
};
layout(std430, set = 0, binding = 5) readonly buffer TileChunkOffsetBuffer {
  int tile_chunk_offsets[];
};
layout(std430, set = 0, binding = 6) readonly buffer PixelFinalBuffer {
  vec4 pixel_finals[];
};
layout(std430, set = 0, binding = 7) readonly buffer PixelLastBuffer {
  int pixel_lasts[];
};
layout(std430, set = 0, binding = 8) writeonly buffer TileEntryGradientBuffer {
  float tile_entry_gradient_values[];
};
#if PHASE_COLLECTS_REMOVAL_COST
layout(std430, set = 0, binding = 9) writeonly buffer TileEntryRemovalCostBuffer {
  float tile_entry_removal_costs[];
};
#endif
layout(std430, set = 0, binding = 10) readonly buffer TilePositionBuffer {
  int tile_positions[];
};

layout(push_constant, std430) uniform PerChunkConstants {
  layout(offset = 0) GpuCompositingParameters parameters;
  layout(offset = 44) int band_row_begin;
  layout(offset = 48) int band_row_end;
  layout(offset = 52) int band_tile_count;
}
constants;

shared GpuSplat chunk_splats[kChunksPerGroup][kChunk];
shared int chunk_positions[kChunksPerGroup][kChunk];
shared float slot_sums[kChunksPerGroup][kChunk * kTermCount];
#if PHASE_COLLECTS_REMOVAL_COST
shared float slot_removal_costs[kChunksPerGroup][kChunk];
#endif

struct BlockPixel {
  int last;
  float transmittance;
  float behind;
  vec3 gradient;
#if PHASE_COLLECTS_REMOVAL_COST
  vec3 remaining_color;
#endif
};

struct SlotTerms {
  vec4 moments;
  vec4 rest;
  float blue;
#if PHASE_COLLECTS_REMOVAL_COST
  float removal_cost;
#endif
  bool has_terms;
};

struct ChunkPlacement {
  int chunk_begin;
  int checkpoint;
  int slot_count;
  int pixel_base;
  int tile_x_begin;
  int tile_y_begin;
};

int ChunkTile(int chunk) {
  int low = 0;
  int high = constants.band_tile_count;
  while (high - low > 1) {
    const int middle = (low + high) / 2;
    if (tile_chunk_offsets[middle] <= chunk) {
      low = middle;
    } else {
      high = middle;
    }
  }
  return low;
}

ChunkPlacement PlaceChunk(int chunk, GpuCompositingParameters parameters) {
  const int band_tile = ChunkTile(chunk);
  const int tile_x = band_tile % parameters.tile_count_x;
  const int tile_row = band_tile / parameters.tile_count_x + constants.band_row_begin;
  const int tile = tile_row * parameters.tile_count_x + tile_x;
  const int end = tile_offsets[tile + 1];
  const int begin = tile_offsets[tile];
  const int chunk_index = chunk - tile_chunk_offsets[band_tile];
  ChunkPlacement placement;
  placement.chunk_begin = begin + chunk_index * kChunk;
  placement.checkpoint = begin / kChunk + band_tile + chunk_index;
  placement.slot_count = min(kChunk, end - placement.chunk_begin);
  placement.pixel_base = band_tile * kTilePixels;
  placement.tile_x_begin = tile_x * kTileSize;
  placement.tile_y_begin = tile_row * kTileSize;
  return placement;
}

int BlockColumn(int block, int lane) {
  return (block % kBlocksX) * kBlockWidth + lane % kBlockWidth;
}

int BlockRow(int block, int lane) {
  return (block / kBlocksX) * kBlockHeight + lane / kBlockWidth;
}

BlockPixel LoadBlockPixel(int block, int lane, ChunkPlacement placement,
                          GpuCompositingParameters parameters) {
  const int column = BlockColumn(block, lane);
  const int row = BlockRow(block, lane);
  const int pixel = row * kTileSize + column;
  BlockPixel state;
  state.last = pixel_lasts[placement.pixel_base + pixel];
  state.transmittance = 1.0;
  state.behind = 0.0;
  state.gradient = vec3(0.0);
#if PHASE_COLLECTS_REMOVAL_COST
  state.remaining_color = vec3(0.0);
#endif
  if (state.last < placement.chunk_begin) {
    return state;
  }
  const int plane = parameters.image_width * parameters.image_height;
  const int image_pixel =
      (placement.tile_x_begin + column) * parameters.image_height + placement.tile_y_begin + row;
  const vec4 gradient =
      vec4(image_gradient[image_pixel], image_gradient[plane + image_pixel],
           image_gradient[2 * plane + image_pixel], image_gradient[3 * plane + image_pixel]);
  const vec4 final_state = pixel_finals[placement.pixel_base + pixel];
  const vec4 front = checkpoints[placement.checkpoint * kTilePixels + pixel];
  precise float background_behind = final_state.w * BackgroundGradientDot(gradient, parameters);
  precise float behind = gradient.x * (final_state.x - front.x) +
                         gradient.y * (final_state.y - front.y) +
                         gradient.z * (final_state.z - front.z) + background_behind;
  state.transmittance = front.w;
  state.behind = behind;
  state.gradient = gradient.xyz;
#if PHASE_COLLECTS_REMOVAL_COST
  state.remaining_color =
      final_state.xyz +
      final_state.w * vec3(parameters.background_red, parameters.background_green,
                           parameters.background_blue) -
      front.xyz;
#endif
  return state;
}

SlotTerms EmptySlotTerms() {
  SlotTerms terms;
  terms.moments = vec4(0.0);
  terms.rest = vec4(0.0);
  terms.blue = 0.0;
#if PHASE_COLLECTS_REMOVAL_COST
  terms.removal_cost = 0.0;
#endif
  terms.has_terms = false;
  return terms;
}

void AddBlockPixelTerms(inout BlockPixel state, int x, int y, GpuSplat splat, int entry,
                        GpuCompositingParameters parameters, inout SlotTerms terms) {
  if (entry > state.last) {
    return;
  }
  precise float center_x = float(x) + 0.5;
  precise float center_y = float(y) + 0.5;
  const SplatPixelAlpha pixel_alpha =
      EvaluateSplatPixelAlpha(splat, x, y, center_x, center_y, parameters);
  if (!pixel_alpha.is_contributing) {
    return;
  }
  const float alpha = pixel_alpha.alpha;
  const vec3 gradient = state.gradient;
  const float transmittance_front = state.transmittance;
  precise float weight = transmittance_front * alpha;
  precise float own_dot = gradient.x * splat.color_red + gradient.y * splat.color_green +
                          gradient.z * splat.color_blue;
  precise float behind = state.behind - weight * own_dot;
  precise float remaining = 1.0 - alpha;
  precise float transmittance = transmittance_front * remaining;
  precise float color_red = weight * gradient.x;
  precise float color_green = weight * gradient.y;
  precise float color_blue = weight * gradient.z;
  terms.rest.z += color_red;
  terms.rest.w += color_green;
  terms.blue += color_blue;
#if PHASE_COLLECTS_REMOVAL_COST
  const vec3 weighted_color =
      weight * vec3(splat.color_red, splat.color_green, splat.color_blue);
  const vec3 remaining_color = state.remaining_color - weighted_color;
  const vec3 change = (alpha / remaining) * remaining_color - weighted_color;
  terms.removal_cost += dot(change, change);
  state.remaining_color = remaining_color;
#endif
  if (!pixel_alpha.is_clamped) {
    precise float alpha_value_gradient = transmittance_front * own_dot - behind / remaining;
    precise float opacity = alpha_value_gradient * pixel_alpha.falloff;
    precise float weighted_x = opacity * pixel_alpha.offset_x;
    precise float weighted_y = opacity * pixel_alpha.offset_y;
    precise float weighted_xx = weighted_x * pixel_alpha.offset_x;
    precise float weighted_xy = weighted_x * pixel_alpha.offset_y;
    precise float weighted_yy = weighted_y * pixel_alpha.offset_y;
    terms.moments += vec4(weighted_x, weighted_y, weighted_xx, weighted_xy);
    terms.rest.x += weighted_yy;
    terms.rest.y += opacity;
  }
  state.transmittance = transmittance;
  state.behind = behind;
  terms.has_terms = true;
}

bool IsBlockTouched(int block, GpuSplat splat, ChunkPlacement placement) {
  const int x_begin = placement.tile_x_begin + (block % kBlocksX) * kBlockWidth;
  const int y_begin = placement.tile_y_begin + (block / kBlocksX) * kBlockHeight;
  return splat.pixel_min_x < x_begin + kBlockWidth && splat.pixel_max_x > x_begin &&
         splat.pixel_min_y < y_begin + kBlockHeight && splat.pixel_max_y > y_begin;
}

float ReduceEightTerms(vec4 low, vec4 high, uint lane) {
  const bool takes_high = (lane & 16u) != 0u;
  const vec4 four = (takes_high ? high : low) + subgroupShuffleXor(takes_high ? low : high, 16u);
  const bool takes_back_pair = (lane & 8u) != 0u;
  const vec2 two = (takes_back_pair ? four.zw : four.xy) +
                   subgroupShuffleXor(takes_back_pair ? four.xy : four.zw, 8u);
  const bool takes_second = (lane & 4u) != 0u;
  float one = (takes_second ? two.y : two.x) + subgroupShuffleXor(takes_second ? two.x : two.y, 4u);
  one += subgroupShuffleXor(one, 2u);
  one += subgroupShuffleXor(one, 1u);
  return one;
}

void StoreSlotTerms(int chunk_slot, int slot, uint lane, SlotTerms terms) {
  const bool has_terms = subgroupBallotBitCount(subgroupBallot(terms.has_terms)) != 0u;
  float lane_sum = 0.0;
  float blue_sum = 0.0;
#if PHASE_COLLECTS_REMOVAL_COST
  float removal_cost_sum = 0.0;
#endif
  if (has_terms) {
    lane_sum = ReduceEightTerms(terms.moments, terms.rest, lane);
    blue_sum = subgroupAdd(terms.blue);
#if PHASE_COLLECTS_REMOVAL_COST
    removal_cost_sum = subgroupAdd(terms.removal_cost);
#endif
  }
  if ((lane & 3u) == 0u) {
    slot_sums[chunk_slot][slot * kTermCount + int(lane >> 2u)] = lane_sum;
  }
  if (lane == 0u) {
    slot_sums[chunk_slot][slot * kTermCount + 8] = blue_sum;
#if PHASE_COLLECTS_REMOVAL_COST
    slot_removal_costs[chunk_slot][slot] = removal_cost_sum;
#endif
  }
}

void WriteSlotGradient(int chunk_slot, int slot) {
  const GpuSplat splat = chunk_splats[chunk_slot][slot];
  const int base = slot * kTermCount;
  const float moment_x = slot_sums[chunk_slot][base];
  const float moment_y = slot_sums[chunk_slot][base + 1];
  const float moment_xx = slot_sums[chunk_slot][base + 2];
  const float moment_xy = slot_sums[chunk_slot][base + 3];
  const float moment_yy = slot_sums[chunk_slot][base + 4];
  precise float mean_x = splat.opacity * (splat.conic_a * moment_x + splat.conic_b * moment_y);
  precise float mean_y = splat.opacity * (splat.conic_b * moment_x + splat.conic_c * moment_y);
  precise float conic_a = -0.5 * splat.opacity * moment_xx;
  precise float conic_b = -splat.opacity * moment_xy;
  precise float conic_c = -0.5 * splat.opacity * moment_yy;
  const int entry_base = chunk_positions[chunk_slot][slot] * kTermCount;
  tile_entry_gradient_values[entry_base] = mean_x;
  tile_entry_gradient_values[entry_base + 1] = mean_y;
  tile_entry_gradient_values[entry_base + 2] = conic_a;
  tile_entry_gradient_values[entry_base + 3] = conic_b;
  tile_entry_gradient_values[entry_base + 4] = conic_c;
  tile_entry_gradient_values[entry_base + 5] = slot_sums[chunk_slot][base + 5];
  tile_entry_gradient_values[entry_base + 6] = slot_sums[chunk_slot][base + 6];
  tile_entry_gradient_values[entry_base + 7] = slot_sums[chunk_slot][base + 7];
  tile_entry_gradient_values[entry_base + 8] = slot_sums[chunk_slot][base + 8];
#if PHASE_COLLECTS_REMOVAL_COST
  tile_entry_removal_costs[chunk_positions[chunk_slot][slot]] =
      slot_removal_costs[chunk_slot][slot];
#endif
}

void WriteZeroSlot(int chunk_slot, int slot) {
  const int entry_base = chunk_positions[chunk_slot][slot] * kTermCount;
  for (int term = 0; term < kTermCount; ++term) {
    tile_entry_gradient_values[entry_base + term] = 0.0;
  }
#if PHASE_COLLECTS_REMOVAL_COST
  tile_entry_removal_costs[chunk_positions[chunk_slot][slot]] = 0.0;
#endif
}

void main() {
  const GpuCompositingParameters parameters = constants.parameters;
  const int chunk_slot = int(gl_SubgroupID);
  const int chunk =
      int(gl_WorkGroupID.y * gl_NumWorkGroups.x + gl_WorkGroupID.x) * kChunksPerGroup +
      chunk_slot;
  if (chunk >= tile_chunk_offsets[constants.band_tile_count]) {
    return;
  }
  const int lane = int(gl_SubgroupInvocationID);
  const ChunkPlacement placement = PlaceChunk(chunk, parameters);
  if (lane < placement.slot_count) {
    chunk_splats[chunk_slot][lane] = splats[tile_splats[placement.chunk_begin + lane]];
    chunk_positions[chunk_slot][lane] = tile_positions[placement.chunk_begin + lane];
  }
  BlockPixel pixels[kBlocks];
  uint active_blocks = 0u;
  [[unroll]] for (int block = 0; block < kBlocks; ++block) {
    pixels[block] = LoadBlockPixel(block, lane, placement, parameters);
    if (subgroupBallot(pixels[block].last >= placement.chunk_begin).x != 0u) {
      active_blocks |= 1u << uint(block);
    }
  }
  subgroupBarrier();
  if (active_blocks == 0u) {
    if (lane < placement.slot_count) {
      WriteZeroSlot(chunk_slot, lane);
    }
    return;
  }
  for (int slot = 0; slot < placement.slot_count; ++slot) {
    const GpuSplat splat = chunk_splats[chunk_slot][slot];
    const int entry = placement.chunk_begin + slot;
    SlotTerms terms = EmptySlotTerms();
    [[unroll]] for (int block = 0; block < kBlocks; ++block) {
      if ((active_blocks & (1u << uint(block))) != 0u && IsBlockTouched(block, splat, placement)) {
        AddBlockPixelTerms(pixels[block], placement.tile_x_begin + BlockColumn(block, lane),
                           placement.tile_y_begin + BlockRow(block, lane), splat, entry,
                           parameters, terms);
      }
    }
    StoreSlotTerms(chunk_slot, slot, uint(lane), terms);
  }
  subgroupBarrier();
  if (lane < placement.slot_count) {
    WriteSlotGradient(chunk_slot, lane);
  }
}

#endif

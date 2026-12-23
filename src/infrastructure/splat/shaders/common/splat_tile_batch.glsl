
const int kSplatTileBatchSize = 256;

shared vec4 splat_batch_geometry[kSplatTileBatchSize];
shared vec4 splat_batch_shading[kSplatTileBatchSize];
shared ivec4 splat_batch_bounds[kSplatTileBatchSize];
shared float splat_batch_blue[kSplatTileBatchSize];
#ifdef SPLAT_TILE_BATCH_WITH_DEPTHS
shared float splat_batch_depths[kSplatTileBatchSize];
#endif
shared uint splat_batch_done_count;

uint SplatTileBatchInvocationCount() {
  return gl_WorkGroupSize.x * gl_WorkGroupSize.y * gl_WorkGroupSize.z;
}

void BeginSplatTileBatches(bool is_done) {
  if (gl_LocalInvocationIndex == 0u) {
    splat_batch_done_count = 0u;
  }
  barrier();
  if (is_done) {
    atomicAdd(splat_batch_done_count, 1u);
  }
}

bool LoadSplatTileBatch(int batch_begin, int batch_end) {
  barrier();
  if (splat_batch_done_count == SplatTileBatchInvocationCount()) {
    return false;
  }
  for (uint slot = gl_LocalInvocationIndex;
       slot < uint(kSplatTileBatchSize) && batch_begin + int(slot) < batch_end;
       slot += SplatTileBatchInvocationCount()) {
    const int index = tile_splats[batch_begin + int(slot)];
    const GpuSplat splat = splats[index];
    splat_batch_geometry[slot] = vec4(splat.mean_x, splat.mean_y, splat.conic_a, splat.conic_b);
    splat_batch_shading[slot] =
        vec4(splat.conic_c, splat.opacity, splat.color_red, splat.color_green);
    splat_batch_bounds[slot] =
        ivec4(splat.pixel_min_x, splat.pixel_min_y, splat.pixel_max_x, splat.pixel_max_y);
    splat_batch_blue[slot] = splat.color_blue;
#ifdef SPLAT_TILE_BATCH_WITH_DEPTHS
    splat_batch_depths[slot] = splat_depths[index];
#endif
  }
  barrier();
  return true;
}

int SplatTileBatchCount(int batch_begin, int batch_end) {
  return min(kSplatTileBatchSize, batch_end - batch_begin);
}

GpuSplat BatchedSplat(int slot) {
  const vec4 geometry = splat_batch_geometry[slot];
  const vec4 shading = splat_batch_shading[slot];
  const ivec4 bounds = splat_batch_bounds[slot];
  return GpuSplat(geometry.x, geometry.y, geometry.z, geometry.w, shading.x, shading.y, shading.z,
                  shading.w, splat_batch_blue[slot], bounds.x, bounds.y, bounds.z, bounds.w, 0, 0,
                  0, 0);
}

void FinishSplatTileBatchPixel() {
  atomicAdd(splat_batch_done_count, 1u);
}

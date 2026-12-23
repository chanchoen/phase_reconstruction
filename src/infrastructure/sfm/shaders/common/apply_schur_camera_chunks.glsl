#ifndef COMMON_APPLY_SCHUR_CAMERA_CHUNKS_GLSL_
#define COMMON_APPLY_SCHUR_CAMERA_CHUNKS_GLSL_

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, set = 0, binding = PHASE_SFM_POINT_PRODUCT_BINDING) readonly buffer
    PointProductBuffer {
  GpuPointProduct point_products[];
};
layout(std430, set = 0, binding = PHASE_SFM_CAMERA_CHUNK_BINDING) readonly buffer
    CameraChunkBuffer {
  GpuCameraChunk camera_chunks[];
};
layout(std430, set = 0, binding = PHASE_SFM_CHUNK_SUM_BINDING) writeonly buffer ChunkSumBuffer {
  float chunk_sums[];
};

void main() {
  const uint chunk = gl_GlobalInvocationID.x;
  if (chunk >= constants.item_count) {
    return;
  }
  const uint camera = camera_chunks[chunk].camera;
  const CameraFrame frame = LoadCameraFrame(camera);
  float sums[kReducedOutputSize];
  for (uint index = 0u; index < kReducedOutputSize; ++index) {
    sums[index] = 0.0;
  }
  for (uint slot = camera_chunks[chunk].first_slot; slot < camera_chunks[chunk + 1u].first_slot;
       ++slot) {
    const uint point = observation_points[camera_observations[slot]];
    AddCameraProduct(slot, frame,
                     vec3(point_products[point].product[0], point_products[point].product[1],
                          point_products[point].product[2]),
                     sums);
  }
  const uint base = chunk * kReducedOutputSize;
  for (uint index = 0u; index < kReducedOutputSize; ++index) {
    chunk_sums[base + index] = sums[index];
  }
}

#endif

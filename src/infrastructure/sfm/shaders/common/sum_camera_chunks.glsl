#ifndef COMMON_SUM_CAMERA_CHUNKS_GLSL_
#define COMMON_SUM_CAMERA_CHUNKS_GLSL_

layout(local_size_x = 16, local_size_y = 1, local_size_z = 1) in;

layout(std430, set = 0, binding = PHASE_SFM_REDUCED_OUTPUT_BINDING) writeonly buffer
    ReducedOutputBuffer {
  float reduced_output[];
};
layout(std430, set = 0, binding = PHASE_SFM_CAMERA_CHUNK_OFFSET_BINDING) readonly buffer
    CameraChunkOffsetBuffer {
  uint camera_chunk_offsets[];
};
layout(std430, set = 0, binding = PHASE_SFM_CHUNK_SUM_BINDING) readonly buffer ChunkSumBuffer {
  float chunk_sums[];
};

void main() {
  const uint camera = gl_GlobalInvocationID.x;
  if (camera >= constants.item_count) {
    return;
  }
  float sums[kReducedOutputSize];
  for (uint index = 0u; index < kReducedOutputSize; ++index) {
    sums[index] = 0.0;
  }
  for (uint chunk = camera_chunk_offsets[camera]; chunk < camera_chunk_offsets[camera + 1u];
       ++chunk) {
    for (uint index = 0u; index < kReducedOutputSize; ++index) {
      sums[index] += chunk_sums[chunk * kReducedOutputSize + index];
    }
  }
  const uint base = camera * kReducedOutputSize;
  for (uint index = 0u; index < kReducedOutputSize; ++index) {
    reduced_output[base + index] = sums[index];
  }
}

#endif

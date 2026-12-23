#ifndef COMMON_CALCULATE_CAMERA_BLOCKS_GLSL_
#define COMMON_CALCULATE_CAMERA_BLOCKS_GLSL_

layout(local_size_x = 16, local_size_y = 1, local_size_z = 1) in;

#include "common/point_blocks.glsl"

layout(std430, set = 0, binding = PHASE_SFM_CAMERA_BLOCK_BINDING) writeonly buffer
    CameraBlockBuffer {
  float camera_blocks[];
};

void main() {
  const uint camera = gl_GlobalInvocationID.x;
  if (camera >= constants.item_count) {
    return;
  }
  float record[kCameraRecordSize];
  for (uint index = 0u; index < kCameraRecordSize; ++index) {
    record[index] = 0.0;
  }
  for (uint slot = camera_offsets[camera]; slot < camera_offsets[camera + 1u]; ++slot) {
    const uint observation = camera_observations[slot];
    const Observation values = LoadObservation(observation, camera);
    const uint point = observation_points[observation];
    const mat3 inverse_block = LoadInverseBlock(point);
    const vec3 eliminated =
        vec3(point_blocks[point].eliminated[0], point_blocks[point].eliminated[1],
             point_blocks[point].eliminated[2]);
    vec3 coupling[CAMERA_SIZE];
    for (uint column = 0u; column < CAMERA_SIZE; ++column) {
      coupling[column] = vec3(0.0);
    }
    for (uint row = 0u; row < RESIDUAL_SIZE; ++row) {
      const vec3 point_jacobian =
          vec3(values.point[row * 3u], values.point[row * 3u + 1u], values.point[row * 3u + 2u]);
      const float moved = values.residual[row] - dot(point_jacobian, eliminated);
      for (uint column = 0u; column < CAMERA_SIZE; ++column) {
        const float entry = values.camera[row * CAMERA_SIZE + column];
        record[kCameraGradientOffset + column] += entry * values.residual[row];
        record[kCameraRightHandSideOffset + column] -= entry * moved;
        record[kCameraDiagonalOffset + column] += entry * entry;
        coupling[column] += point_jacobian * entry;
        for (uint other = 0u; other < CAMERA_SIZE; ++other) {
          record[kCameraBlockOffset + column * CAMERA_SIZE + other] +=
              entry * values.camera[row * CAMERA_SIZE + other];
        }
      }
      for (uint column = 0u; column < SHARED_SIZE; ++column) {
        const float entry = values.shared_block[row * SHARED_SIZE + column];
        record[kCameraSharedGradientOffset + column] += entry * values.residual[row];
        record[kCameraSharedRightHandSideOffset + column] -= entry * moved;
        for (uint other = 0u; other < SHARED_SIZE; ++other) {
          record[kCameraSharedBlockOffset + column * SHARED_SIZE + other] +=
              entry * values.shared_block[row * SHARED_SIZE + other];
        }
      }
    }
    for (uint column = 0u; column < CAMERA_SIZE; ++column) {
      const vec3 solved = inverse_block * coupling[column];
      for (uint other = 0u; other < CAMERA_SIZE; ++other) {
        record[kCameraBlockOffset + other * CAMERA_SIZE + column] -= dot(coupling[other], solved);
      }
    }
  }
  const uint base = camera * kCameraRecordSize;
  for (uint index = 0u; index < kCameraRecordSize; ++index) {
    camera_blocks[base + index] = record[index];
  }
}

#endif

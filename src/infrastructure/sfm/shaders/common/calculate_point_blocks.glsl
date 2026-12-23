#ifndef COMMON_CALCULATE_POINT_BLOCKS_GLSL_
#define COMMON_CALCULATE_POINT_BLOCKS_GLSL_

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, set = 0, binding = PHASE_SFM_POINT_BLOCK_BINDING) writeonly buffer PointBlockBuffer {
  GpuPointBlock point_blocks[];
};
layout(std430, set = 0, binding = PHASE_SFM_POINT_SHARED_BINDING) writeonly buffer
    PointSharedBuffer {
  float point_shared[];
};

struct PointSystem {
  vec3 gradient;
  mat3 block;
  float coupling[3u * SHARED_SIZE];
};

PointSystem CalculatePointSystem(uint point) {
  PointSystem system;
  system.gradient = vec3(0.0);
  system.block = mat3(0.0);
  for (uint index = 0u; index < 3u * SHARED_SIZE; ++index) {
    system.coupling[index] = 0.0;
  }
  for (uint observation = point_offsets[point]; observation < point_offsets[point + 1u];
       ++observation) {
    const Observation values = LoadObservation(observation, observation_cameras[observation]);
    for (uint row = 0u; row < RESIDUAL_SIZE; ++row) {
      const vec3 jacobian =
          vec3(values.point[row * 3u], values.point[row * 3u + 1u], values.point[row * 3u + 2u]);
      system.gradient += jacobian * values.residual[row];
      system.block += outerProduct(jacobian, jacobian);
      for (uint axis = 0u; axis < 3u; ++axis) {
        for (uint column = 0u; column < SHARED_SIZE; ++column) {
          system.coupling[axis * SHARED_SIZE + column] +=
              jacobian[axis] * values.shared_block[row * SHARED_SIZE + column];
        }
      }
    }
  }
  return system;
}

vec3 CalculateExtraDiagonal(mat3 block) {
  vec3 extra;
  for (uint axis = 0u; axis < 3u; ++axis) {
    extra[axis] = max(block[axis][axis], kMinDiagonal) * (1.0 + constants.damping) -
                  block[axis][axis];
  }
  return extra;
}

mat3 CalculateInverseBlock(mat3 block, vec3 extra) {
  mat3 damped = block;
  for (uint axis = 0u; axis < 3u; ++axis) {
    damped[axis][axis] += extra[axis];
  }
  const float block_scale = 1.0 / max(max(damped[0][0], damped[1][1]), damped[2][2]);
  return inverse(damped * block_scale) * block_scale;
}

void WritePointBlock(uint point, mat3 inverse_block, vec3 gradient, vec3 extra) {
  const vec3 eliminated = inverse_block * gradient;
  for (uint row = 0u; row < 3u; ++row) {
    for (uint column = 0u; column < 3u; ++column) {
      point_blocks[point].inverse[row * 3u + column] = inverse_block[column][row];
    }
    point_blocks[point].gradient[row] = gradient[row];
    point_blocks[point].extra[row] = extra[row];
    point_blocks[point].eliminated[row] = eliminated[row];
  }
}

void WritePointShared(uint point, mat3 inverse_block, PointSystem system) {
  for (uint first = 0u; first < SHARED_SIZE; ++first) {
    for (uint second = 0u; second < SHARED_SIZE; ++second) {
      const vec3 left = vec3(system.coupling[first], system.coupling[SHARED_SIZE + first],
                             system.coupling[2u * SHARED_SIZE + first]);
      const vec3 right = vec3(system.coupling[second], system.coupling[SHARED_SIZE + second],
                              system.coupling[2u * SHARED_SIZE + second]);
      point_shared[point * SHARED_SIZE * SHARED_SIZE + first * SHARED_SIZE + second] =
          dot(left, inverse_block * right);
    }
  }
}

void main() {
  const uint point = gl_GlobalInvocationID.x;
  if (point >= constants.item_count) {
    return;
  }
  const PointSystem system = CalculatePointSystem(point);
  const vec3 extra = CalculateExtraDiagonal(system.block);
  const mat3 inverse_block = CalculateInverseBlock(system.block, extra);
  WritePointBlock(point, inverse_block, system.gradient, extra);
  WritePointShared(point, inverse_block, system);
}

#endif

#ifndef BUNDLE_ADJUSTMENT_BUNDLE_ADJUSTMENT_OBSERVATION_GLSL_
#define BUNDLE_ADJUSTMENT_BUNDLE_ADJUSTMENT_OBSERVATION_GLSL_

#include "bundle_adjustment/bundle_adjustment_layout.glsl"

#ifndef LINEARIZATION_BINDING
#define LINEARIZATION_BINDING PHASE_SFM_LINEARIZATION_BINDING
#endif

layout(std430, set = 0, binding = LINEARIZATION_BINDING) readonly buffer LinearizationBuffer {
  float linearization[];
};

struct ObservationRecord {
  vec3 point_gradients[2];
  vec3 camera_point;
  float shared_gradients[RESIDUAL_SIZE * SHARED_SIZE];
};

ObservationRecord LoadRecord(uint record) {
  const uint base = record * kLinearizationSize;
  ObservationRecord values;
  values.point_gradients[0] =
      vec3(linearization[base + kPointJacobianOffset], linearization[base + kPointJacobianOffset + 1u],
           linearization[base + kPointJacobianOffset + 2u]);
  values.point_gradients[1] =
      vec3(linearization[base + kPointJacobianOffset + 3u],
           linearization[base + kPointJacobianOffset + 4u],
           linearization[base + kPointJacobianOffset + 5u]);
  values.camera_point =
      vec3(linearization[base + kCameraPointOffset], linearization[base + kCameraPointOffset + 1u],
           linearization[base + kCameraPointOffset + 2u]);
  for (uint index = 0u; index < RESIDUAL_SIZE * SHARED_SIZE; ++index) {
    values.shared_gradients[index] = linearization[base + kSharedJacobianOffset + index];
  }
  return values;
}

Observation LoadObservation(uint record, uint camera) {
  const ObservationRecord compact = LoadRecord(record);
  const mat3 rotation = LoadRotation(camera);
  const uint base = record * kLinearizationSize;
  Observation values;
  for (uint row = 0u; row < RESIDUAL_SIZE; ++row) {
    const vec3 by_rotation = cross(compact.camera_point, compact.point_gradients[row]);
    const vec3 by_world = compact.point_gradients[row] * rotation;
    values.residual[row] = linearization[base + row];
    for (uint axis = 0u; axis < 3u; ++axis) {
      values.camera[row * CAMERA_SIZE + axis] = by_rotation[axis];
      values.camera[row * CAMERA_SIZE + 3u + axis] = compact.point_gradients[row][axis];
      values.point[row * 3u + axis] = by_world[axis];
    }
  }
  for (uint index = 0u; index < RESIDUAL_SIZE * SHARED_SIZE; ++index) {
    values.shared_block[index] = compact.shared_gradients[index];
  }
  return values;
}

#endif

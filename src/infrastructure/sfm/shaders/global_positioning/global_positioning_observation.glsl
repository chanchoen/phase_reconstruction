#ifndef GLOBAL_POSITIONING_GLOBAL_POSITIONING_OBSERVATION_GLSL_
#define GLOBAL_POSITIONING_GLOBAL_POSITIONING_OBSERVATION_GLSL_

#include "global_positioning/global_positioning_layout.glsl"

#ifndef LINEARIZATION_BINDING
#define LINEARIZATION_BINDING PHASE_SFM_LINEARIZATION_BINDING
#endif

layout(std430, set = 0, binding = LINEARIZATION_BINDING) readonly buffer LinearizationBuffer {
  GpuGlobalPositioningObservation linearization[];
};

struct ObservationRecord {
  vec3 offset;
  vec3 error;
  float scale;
  float root_weight;
  float removed;
};

ObservationRecord LoadRecord(uint record) {
  ObservationRecord values;
  values.offset = vec3(linearization[record].offset[0], linearization[record].offset[1],
                       linearization[record].offset[2]);
  values.error = vec3(linearization[record].error[0], linearization[record].error[1],
                      linearization[record].error[2]);
  values.scale = linearization[record].scale;
  const float weight = linearization[record].weight;
  const float squared_length = dot(values.offset, values.offset);
  const float curvature = weight * squared_length;
  const float damped_curvature = max(curvature, kMinDiagonal) * (1.0 + constants.damping);
  values.removed =
      squared_length > 0.0
          ? (1.0 - sqrt(max(0.0, 1.0 - curvature / damped_curvature))) / squared_length
          : 0.0;
  values.root_weight = sqrt(weight);
  return values;
}

vec3 CalculateRootProduct(const ObservationRecord values, vec3 direction) {
  return values.root_weight *
         (direction - values.removed * values.offset * dot(values.offset, direction));
}

Observation LoadObservation(uint record, uint camera) {
  const ObservationRecord compact = LoadRecord(record);
  const vec3 residual = CalculateRootProduct(compact, compact.error);
  Observation values;
  for (uint column = 0u; column < 3u; ++column) {
    vec3 axis = vec3(0.0);
    axis[column] = 1.0;
    const vec3 root = CalculateRootProduct(compact, axis);
    for (uint row = 0u; row < 3u; ++row) {
      values.camera[row * 3u + column] = compact.scale * root[row];
      values.point[row * 3u + column] = -compact.scale * root[row];
    }
  }
  for (uint row = 0u; row < 3u; ++row) {
    values.residual[row] = residual[row];
    values.shared_block[row] = 0.0;
  }
  return values;
}

#endif

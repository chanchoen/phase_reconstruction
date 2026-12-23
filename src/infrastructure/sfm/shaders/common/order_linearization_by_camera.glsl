#ifndef COMMON_ORDER_LINEARIZATION_BY_CAMERA_GLSL_
#define COMMON_ORDER_LINEARIZATION_BY_CAMERA_GLSL_

layout(local_size_x = 256, local_size_y = 1, local_size_z = 1) in;

layout(std430, set = 0, binding = PHASE_SFM_LINEARIZATION_BINDING) readonly buffer
    LinearizationBuffer {
  float linearization[];
};
layout(std430, set = 0, binding = PHASE_SFM_CAMERA_LINEARIZATION_BINDING) writeonly buffer
    CameraLinearizationBuffer {
  float camera_linearization[];
};

void main() {
  const uint slot = gl_GlobalInvocationID.x;
  if (slot >= constants.item_count) {
    return;
  }
  const uint source = camera_observations[slot] * kLinearizationSize;
  const uint target = slot * kLinearizationSize;
  for (uint index = 0u; index < kLinearizationSize; ++index) {
    camera_linearization[target + index] = linearization[source + index];
  }
}

#endif

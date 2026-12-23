#ifndef BUNDLE_ADJUSTMENT_BUNDLE_ADJUSTMENT_LAYOUT_GLSL_
#define BUNDLE_ADJUSTMENT_BUNDLE_ADJUSTMENT_LAYOUT_GLSL_

#include "common/sparse_least_squares_contract.h"

#define RESIDUAL_SIZE PHASE_SFM_BUNDLE_ADJUSTMENT_RESIDUAL_SIZE
#define CAMERA_SIZE PHASE_SFM_BUNDLE_ADJUSTMENT_CAMERA_SIZE
#ifdef TANGENTIAL_DISTORTION
#define SHARED_SIZE PHASE_SFM_TANGENTIAL_BUNDLE_ADJUSTMENT_SHARED_SIZE
#else
#define SHARED_SIZE PHASE_SFM_BUNDLE_ADJUSTMENT_SHARED_SIZE
#endif

#include "common/least_squares_layout.glsl"

const uint kPointJacobianOffset = PHASE_SFM_BUNDLE_ADJUSTMENT_POINT_JACOBIAN_OFFSET;
const uint kCameraPointOffset = PHASE_SFM_BUNDLE_ADJUSTMENT_CAMERA_POINT_OFFSET;
const uint kSharedJacobianOffset = PHASE_SFM_BUNDLE_ADJUSTMENT_SHARED_JACOBIAN_OFFSET;
const uint kLinearizationSize = kSharedJacobianOffset + RESIDUAL_SIZE * SHARED_SIZE;

struct GpuBundleAdjustmentCamera {
  float rotation[9];
  float translation[3];
};

layout(std430, set = 0, binding = PHASE_SFM_FIRST_STATE_BINDING + PHASE_SFM_CAMERA_STATE_SLOT)
    readonly buffer CameraStateBuffer {
  GpuBundleAdjustmentCamera camera_states[];
};

mat3 LoadRotation(uint camera) {
  return mat3(camera_states[camera].rotation[0], camera_states[camera].rotation[3],
              camera_states[camera].rotation[6], camera_states[camera].rotation[1],
              camera_states[camera].rotation[4], camera_states[camera].rotation[7],
              camera_states[camera].rotation[2], camera_states[camera].rotation[5],
              camera_states[camera].rotation[8]);
}

#endif

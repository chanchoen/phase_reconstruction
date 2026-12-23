#ifndef COMMON_LEAST_SQUARES_LAYOUT_GLSL_
#define COMMON_LEAST_SQUARES_LAYOUT_GLSL_

#include "common/sparse_least_squares_contract.h"

const uint kCameraGradientOffset = PHASE_SFM_CAMERA_GRADIENT_VECTOR * CAMERA_SIZE;
const uint kCameraRightHandSideOffset = PHASE_SFM_CAMERA_RIGHT_HAND_SIDE_VECTOR * CAMERA_SIZE;
const uint kCameraDiagonalOffset = PHASE_SFM_CAMERA_DIAGONAL_VECTOR * CAMERA_SIZE;
const uint kCameraBlockOffset = PHASE_SFM_CAMERA_VECTOR_COUNT * CAMERA_SIZE;
const uint kCameraSharedRecordOffset = kCameraBlockOffset + CAMERA_SIZE * CAMERA_SIZE;
const uint kCameraSharedGradientOffset =
    kCameraSharedRecordOffset + PHASE_SFM_SHARED_GRADIENT_VECTOR * SHARED_SIZE;
const uint kCameraSharedRightHandSideOffset =
    kCameraSharedRecordOffset + PHASE_SFM_SHARED_RIGHT_HAND_SIDE_VECTOR * SHARED_SIZE;
const uint kCameraSharedBlockOffset =
    kCameraSharedRecordOffset + PHASE_SFM_SHARED_VECTOR_COUNT * SHARED_SIZE;
const uint kCameraRecordSize = kCameraSharedBlockOffset + SHARED_SIZE * SHARED_SIZE;
const uint kReducedOutputSize = CAMERA_SIZE + SHARED_SIZE;
const float kMinDiagonal = PHASE_SFM_MIN_DIAGONAL;

struct GpuPointBlock {
  float inverse[9];
  float gradient[3];
  float extra[3];
  float eliminated[3];
};

struct GpuPointProduct {
  float product[3];
  float predicted_decrease;
};

struct GpuCameraChunk {
  uint first_slot;
  uint camera;
};

layout(std430, set = 0, binding = PHASE_SFM_OBSERVATION_CAMERA_BINDING) readonly buffer
    ObservationCameraBuffer {
  uint observation_cameras[];
};
layout(std430, set = 0, binding = PHASE_SFM_OBSERVATION_POINT_BINDING) readonly buffer
    ObservationPointBuffer {
  uint observation_points[];
};
layout(std430, set = 0, binding = PHASE_SFM_POINT_OFFSET_BINDING) readonly buffer
    PointOffsetBuffer {
  uint point_offsets[];
};
layout(std430, set = 0, binding = PHASE_SFM_CAMERA_OFFSET_BINDING) readonly buffer
    CameraOffsetBuffer {
  uint camera_offsets[];
};
layout(std430, set = 0, binding = PHASE_SFM_CAMERA_OBSERVATION_BINDING) readonly buffer
    CameraObservationBuffer {
  uint camera_observations[];
};
layout(std430, set = 0, binding = PHASE_SFM_CAMERA_SHARED_BINDING) readonly buffer
    CameraSharedBuffer {
  uint camera_shared[];
};

layout(push_constant, std430) uniform LeastSquaresConstants {
  uint item_count;
  uint camera_count;
  float damping;
  float huber_scale;
}
constants;

struct Observation {
  float residual[RESIDUAL_SIZE];
  float camera[RESIDUAL_SIZE * CAMERA_SIZE];
  float shared_block[RESIDUAL_SIZE * SHARED_SIZE];
  float point[RESIDUAL_SIZE * 3];
};

float CalculateHuberWeight(float error_norm) {
  return error_norm <= constants.huber_scale ? 1.0 : constants.huber_scale / error_norm;
}

#endif

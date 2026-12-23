#ifndef GLOBAL_POSITIONING_GLOBAL_POSITIONING_LAYOUT_GLSL_
#define GLOBAL_POSITIONING_GLOBAL_POSITIONING_LAYOUT_GLSL_

#include "common/sparse_least_squares_contract.h"

#define RESIDUAL_SIZE PHASE_SFM_GLOBAL_POSITIONING_RESIDUAL_SIZE
#define CAMERA_SIZE PHASE_SFM_GLOBAL_POSITIONING_CAMERA_SIZE
#define SHARED_SIZE PHASE_SFM_GLOBAL_POSITIONING_SHARED_SIZE

#include "common/least_squares_layout.glsl"

const uint kLinearizationSize = PHASE_SFM_GLOBAL_POSITIONING_LINEARIZATION_SIZE;

struct GpuGlobalPositioningObservation {
  float offset[3];
  float error[3];
  float scale;
  float weight;
};

#endif

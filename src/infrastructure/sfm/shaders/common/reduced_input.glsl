#ifndef COMMON_REDUCED_INPUT_GLSL_
#define COMMON_REDUCED_INPUT_GLSL_

#include "common/sparse_least_squares_contract.h"

layout(std430, set = 0, binding = PHASE_SFM_REDUCED_INPUT_BINDING) readonly buffer
    ReducedInputBuffer {
  float reduced_input[];
};

#endif

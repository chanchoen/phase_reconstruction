#ifndef FEATURE_EXTRACTION_BLUR_SCALE_SPACE_LEVEL_GLSL_
#define FEATURE_EXTRACTION_BLUR_SCALE_SPACE_LEVEL_GLSL_

#include "feature_extraction/scale_space_layout.glsl"

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(std430, set = 0, binding = PHASE_SFM_SOURCE_LEVEL_BINDING) readonly buffer
    SourceLevelBuffer {
  float source_levels[];
};
layout(std430, set = 0, binding = PHASE_SFM_DESTINATION_LEVEL_BINDING) writeonly buffer
    DestinationLevelBuffer {
  float destination_levels[];
};
layout(std430, set = 0, binding = PHASE_SFM_BLUR_WEIGHT_BINDING) readonly buffer BlurWeightBuffer {
  float blur_weights[];
};

float ReadSource(ivec2 pixel) {
  const ivec2 last = ivec2(constants.width, constants.height) - 1;
  const ivec2 clamped = clamp(pixel, ivec2(0), last);
  const uint level_size = constants.width * constants.height;
  return source_levels[constants.source_level * level_size +
                       uint(clamped.y) * constants.width + uint(clamped.x)];
}

void main() {
  const ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
  if (pixel.x >= int(constants.width) || pixel.y >= int(constants.height)) {
    return;
  }
  const uint weights = constants.weight_row * kBlurWeightRowSize;
  float sum = blur_weights[weights] * ReadSource(pixel);
  for (int tap = 1; tap <= int(constants.radius); ++tap) {
    sum += blur_weights[weights + uint(tap)] *
           (ReadSource(pixel - tap * BLUR_STEP) + ReadSource(pixel + tap * BLUR_STEP));
  }
  const uint level_size = constants.width * constants.height;
  destination_levels[constants.destination_level * level_size +
                     uint(pixel.y) * constants.width + uint(pixel.x)] = sum;
}

#endif

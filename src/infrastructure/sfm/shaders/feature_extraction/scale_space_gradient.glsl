#ifndef FEATURE_EXTRACTION_SCALE_SPACE_GRADIENT_GLSL_
#define FEATURE_EXTRACTION_SCALE_SPACE_GRADIENT_GLSL_

#include "feature_extraction/scale_space_layout.glsl"

layout(std430, set = 0, binding = PHASE_SFM_SOURCE_LEVEL_BINDING) readonly buffer
    SourceLevelBuffer {
  float source_levels[];
};
layout(std430, set = 0, binding = PHASE_SFM_KEYPOINT_BINDING) readonly buffer KeypointBuffer {
  GpuKeypoint keypoints[];
};

const float kTwoPi = 6.283185307179586;

float ReadLevel(uint level_base, int x, int y) {
  return source_levels[level_base + uint(y) * constants.width + uint(x)];
}

vec2 CalculateGradientMagnitudeAndAngle(uint level_base, int x, int y) {
  const int last_column = int(constants.width) - 1;
  const int last_row = int(constants.height) - 1;
  float gradient_x;
  if (x == 0) {
    gradient_x = ReadLevel(level_base, 1, y) - ReadLevel(level_base, 0, y);
  } else if (x == last_column) {
    gradient_x = ReadLevel(level_base, x, y) - ReadLevel(level_base, x - 1, y);
  } else {
    gradient_x = 0.5 * (ReadLevel(level_base, x + 1, y) - ReadLevel(level_base, x - 1, y));
  }
  float gradient_y;
  if (y == 0) {
    gradient_y = ReadLevel(level_base, x, 1) - ReadLevel(level_base, x, 0);
  } else if (y == last_row) {
    gradient_y = ReadLevel(level_base, x, y) - ReadLevel(level_base, x, y - 1);
  } else {
    gradient_y = 0.5 * (ReadLevel(level_base, x, y + 1) - ReadLevel(level_base, x, y - 1));
  }
  const float magnitude = sqrt(gradient_x * gradient_x + gradient_y * gradient_y);
  float angle = magnitude > 0.0 ? atan(gradient_y, gradient_x) : 0.0;
  if (angle < 0.0) {
    angle += kTwoPi;
  }
  return vec2(magnitude, angle);
}

vec2 ReadKeypointPosition(uint keypoint) {
  return vec2(keypoints[keypoint].x, keypoints[keypoint].y);
}

float ReadKeypointSigma(uint keypoint) {
  return keypoints[keypoint].sigma;
}

uint ReadKeypointLevelBase(uint keypoint) {
  return uint(keypoints[keypoint].level) * constants.width * constants.height;
}

#endif

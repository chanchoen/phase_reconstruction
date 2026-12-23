#ifndef GLOBAL_POSITIONING_GLOBAL_POSITIONING_PRODUCTS_GLSL_
#define GLOBAL_POSITIONING_GLOBAL_POSITIONING_PRODUCTS_GLSL_

#include "global_positioning/global_positioning_observation.glsl"

#include "common/reduced_input.glsl"

struct CameraFrame {
  vec3 shift;
};

CameraFrame LoadCameraFrame(uint camera) {
  const uint base = camera * CAMERA_SIZE;
  CameraFrame frame;
  frame.shift = vec3(reduced_input[base], reduced_input[base + 1u], reduced_input[base + 2u]);
  return frame;
}

vec3 CalculatePointProduct(uint record, const CameraFrame frame) {
  const ObservationRecord values = LoadRecord(record);
  return -values.scale * values.scale *
         CalculateRootProduct(values, CalculateRootProduct(values, frame.shift));
}

void AddCameraProduct(uint record, const CameraFrame frame, vec3 eliminated,
                      inout float sums[kReducedOutputSize]) {
  const ObservationRecord values = LoadRecord(record);
  const vec3 by_shift =
      values.scale * values.scale *
      CalculateRootProduct(values, CalculateRootProduct(values, frame.shift + eliminated));
  sums[0] += by_shift.x;
  sums[1] += by_shift.y;
  sums[2] += by_shift.z;
}

#endif

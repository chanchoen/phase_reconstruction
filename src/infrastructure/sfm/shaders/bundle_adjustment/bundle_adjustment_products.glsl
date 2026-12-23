#ifndef BUNDLE_ADJUSTMENT_BUNDLE_ADJUSTMENT_PRODUCTS_GLSL_
#define BUNDLE_ADJUSTMENT_BUNDLE_ADJUSTMENT_PRODUCTS_GLSL_

#include "bundle_adjustment/bundle_adjustment_observation.glsl"

#include "common/reduced_input.glsl"

struct CameraFrame {
  mat3 rotation;
  vec3 turn;
  vec3 shift;
  float shared_step[SHARED_SIZE];
};

CameraFrame LoadCameraFrame(uint camera) {
  const uint base = camera * CAMERA_SIZE;
  const uint shared_base =
      constants.camera_count * CAMERA_SIZE + camera_shared[camera] * SHARED_SIZE;
  CameraFrame frame;
  frame.rotation = LoadRotation(camera);
  frame.turn = vec3(reduced_input[base], reduced_input[base + 1u], reduced_input[base + 2u]);
  frame.shift = vec3(reduced_input[base + 3u], reduced_input[base + 4u], reduced_input[base + 5u]);
  for (uint column = 0u; column < SHARED_SIZE; ++column) {
    frame.shared_step[column] = reduced_input[shared_base + column];
  }
  return frame;
}

vec2 CalculateResidualProduct(const ObservationRecord values, const CameraFrame frame,
                               vec3 moved_point) {
  vec2 product =
      vec2(dot(values.point_gradients[0], moved_point), dot(values.point_gradients[1], moved_point));
  for (uint column = 0u; column < SHARED_SIZE; ++column) {
    product.x += values.shared_gradients[column] * frame.shared_step[column];
    product.y += values.shared_gradients[SHARED_SIZE + column] * frame.shared_step[column];
  }
  return product;
}

vec3 CalculatePointProduct(uint record, const CameraFrame frame) {
  const ObservationRecord values = LoadRecord(record);
  const vec2 product = CalculateResidualProduct(
      values, frame, cross(frame.turn, values.camera_point) + frame.shift);
  return (values.point_gradients[0] * product.x + values.point_gradients[1] * product.y) *
         frame.rotation;
}

void AddCameraProduct(uint record, const CameraFrame frame, vec3 eliminated,
                      inout float sums[kReducedOutputSize]) {
  const ObservationRecord values = LoadRecord(record);
  const vec2 product =
      CalculateResidualProduct(values, frame,
                               cross(frame.turn, values.camera_point) + frame.shift -
                                   frame.rotation * eliminated);
  const vec3 by_shift =
      values.point_gradients[0] * product.x + values.point_gradients[1] * product.y;
  const vec3 by_turn = cross(values.camera_point, by_shift);
  sums[0] += by_turn.x;
  sums[1] += by_turn.y;
  sums[2] += by_turn.z;
  sums[3] += by_shift.x;
  sums[4] += by_shift.y;
  sums[5] += by_shift.z;
  for (uint column = 0u; column < SHARED_SIZE; ++column) {
    sums[CAMERA_SIZE + column] += values.shared_gradients[column] * product.x +
                                  values.shared_gradients[SHARED_SIZE + column] * product.y;
  }
}

#endif

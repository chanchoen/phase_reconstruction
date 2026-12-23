#ifndef COMMON_POINT_PRODUCT_SUM_GLSL_
#define COMMON_POINT_PRODUCT_SUM_GLSL_

#include "common/point_blocks.glsl"

layout(std430, set = 0, binding = PHASE_SFM_POINT_PRODUCT_BINDING) writeonly buffer
    PointProductBuffer {
  GpuPointProduct point_products[];
};

vec3 SumPointProducts(uint point) {
  vec3 sum = vec3(0.0);
  for (uint observation = point_offsets[point]; observation < point_offsets[point + 1u];
       ++observation) {
    sum += CalculatePointProduct(observation, LoadCameraFrame(observation_cameras[observation]));
  }
  return sum;
}

void WritePointProduct(uint point, vec3 product, float predicted_decrease) {
  point_products[point].product[0] = product.x;
  point_products[point].product[1] = product.y;
  point_products[point].product[2] = product.z;
  point_products[point].predicted_decrease = predicted_decrease;
}

#endif

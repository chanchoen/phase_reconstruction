#ifndef COMMON_APPLY_SCHUR_POINTS_GLSL_
#define COMMON_APPLY_SCHUR_POINTS_GLSL_

#include "common/point_product_sum.glsl"

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

void main() {
  const uint point = gl_GlobalInvocationID.x;
  if (point >= constants.item_count) {
    return;
  }
  const vec3 sum = SumPointProducts(point);
  const vec3 eliminated = LoadInverseBlock(point) * sum;
  WritePointProduct(point, eliminated, 0.0);
}

#endif

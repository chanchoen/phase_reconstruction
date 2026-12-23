#ifndef COMMON_BACK_SUBSTITUTE_POINTS_GLSL_
#define COMMON_BACK_SUBSTITUTE_POINTS_GLSL_

#include "common/point_product_sum.glsl"

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

void main() {
  const uint point = gl_GlobalInvocationID.x;
  if (point >= constants.item_count) {
    return;
  }
  const vec3 sum = SumPointProducts(point);
  const mat3 inverse_block = LoadInverseBlock(point);
  const vec3 gradient = vec3(point_blocks[point].gradient[0], point_blocks[point].gradient[1],
                             point_blocks[point].gradient[2]);
  const vec3 extra = vec3(point_blocks[point].extra[0], point_blocks[point].extra[1],
                          point_blocks[point].extra[2]);
  const vec3 step = -(inverse_block * (gradient + sum));
  WritePointProduct(point, step, dot(step, extra * step) - dot(gradient, step));
}

#endif

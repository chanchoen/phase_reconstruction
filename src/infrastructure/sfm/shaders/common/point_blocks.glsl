#ifndef COMMON_POINT_BLOCKS_GLSL_
#define COMMON_POINT_BLOCKS_GLSL_

layout(std430, set = 0, binding = PHASE_SFM_POINT_BLOCK_BINDING) readonly buffer PointBlockBuffer {
  GpuPointBlock point_blocks[];
};

mat3 LoadInverseBlock(uint point) {
  mat3 inverse_block;
  for (uint row = 0u; row < 3u; ++row) {
    for (uint column = 0u; column < 3u; ++column) {
      inverse_block[column][row] = point_blocks[point].inverse[row * 3u + column];
    }
  }
  return inverse_block;
}

#endif

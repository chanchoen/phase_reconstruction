
struct GpuGaussianAdamParameters {
  uint count;
  uint column_count;
  float beta1;
  float beta2;
  float one_minus_beta1;
  float one_minus_beta2;
  float first_bias_correction;
  float second_bias_correction;
  float epsilon;
  uint step;
  uint sh_degree_plus_one;
};

float BFloat16Low(uint packed) {
  return uintBitsToFloat(packed << 16u);
}

float BFloat16High(uint packed) {
  return uintBitsToFloat(packed & 0xffff0000u);
}

uint RoundingNoise(uint element, uint step) {
  uint state = (element * 0x9e3779b9u) ^ (step * 0x85ebca6bu);
  state = state * 747796405u + 2891336453u;
  const uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
  return (word >> 22u) ^ word;
}

uint PackBFloat16Stochastic(float low, float high, uint noise) {
  return ((floatBitsToUint(low) + (noise & 0xffffu)) >> 16u) |
         ((floatBitsToUint(high) + (noise >> 16u)) & 0xffff0000u);
}

const uint kLogScaleColumn = 3u;
const uint kRotationColumn = 6u;
const uint kOpacityColumn = 10u;

bool IsFinite(float value) {
  return (floatBitsToUint(value) & 0x7f800000u) != 0x7f800000u;
}

#include "training/densify/densify_columns.glsl"

const uint kParameterPositionColumn = 0u;
const uint kParameterLogScaleColumn = 3u;
const uint kParameterRotationColumn = 6u;
const uint kParameterOpacityColumn = 10u;
const uint kParameterGeometryColumns = 11u;

float Sigmoid(float value) {
  return 1.0 / (1.0 + exp(-value));
}

float Logit(float probability) {
  const float p = clamp(probability, 1e-6, 1.0 - 1e-6);
  return log(p / (1.0 - p));
}

void QuaternionMatrix(vec4 q, out float r[9]) {
  const float norm = length(q);
  const vec4 u = norm > 1e-12 ? q / norm : vec4(1.0, 0.0, 0.0, 0.0);
  const float w = u.x;
  const float x = u.y;
  const float y = u.z;
  const float z = u.w;
  r[0] = 1.0 - 2.0 * (y * y + z * z);
  r[1] = 2.0 * (x * y - w * z);
  r[2] = 2.0 * (x * z + w * y);
  r[3] = 2.0 * (x * y + w * z);
  r[4] = 1.0 - 2.0 * (x * x + z * z);
  r[5] = 2.0 * (y * z - w * x);
  r[6] = 2.0 * (x * z - w * y);
  r[7] = 2.0 * (y * z + w * x);
  r[8] = 1.0 - 2.0 * (x * x + y * y);
}

uint HashUint(uint value) {
  value = (value ^ 61u) ^ (value >> 16u);
  value *= 9u;
  value = value ^ (value >> 4u);
  value *= 0x27d4eb2du;
  return value ^ (value >> 15u);
}

float HashUnit(uint value) {
  return float(HashUint(value) >> 8u) * (1.0 / 16777216.0);
}

vec2 HashNormal2(uint seed) {
  const float u1 = max(HashUnit(seed), 1e-7);
  const float u2 = HashUnit(seed * 747796405u + 2891336453u);
  const float radius = sqrt(-2.0 * log(u1));
  const float angle = 6.28318530718 * u2;
  return radius * vec2(cos(angle), sin(angle));
}

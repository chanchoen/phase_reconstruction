#ifndef COMMON_CORRECTLY_ROUNDED_GLSL_
#define COMMON_CORRECTLY_ROUNDED_GLSL_

bool IsInRefinableRange(float value) {
  const uint exponent = (floatBitsToUint(value) >> 23u) & 0xffu;
  return exponent >= 67u && exponent <= 187u;
}

float DivideRn(float numerator, float denominator) {
  precise float quotient = numerator / denominator;
  if (!IsInRefinableRange(numerator) || !IsInRefinableRange(denominator) ||
      !IsInRefinableRange(quotient)) {
    return quotient;
  }
  precise float reciprocal = 1.0 / denominator;
  precise float reciprocal_error = fma(-denominator, reciprocal, 1.0);
  precise float refined_reciprocal = fma(reciprocal_error, reciprocal, reciprocal);
  precise float remainder = fma(-denominator, quotient, numerator);
  precise float result = fma(remainder, refined_reciprocal, quotient);
  return result;
}

vec3 DivideRn(vec3 numerator, float denominator) {
  return vec3(DivideRn(numerator.x, denominator), DivideRn(numerator.y, denominator),
              DivideRn(numerator.z, denominator));
}

vec4 DivideRn(vec4 numerator, float denominator) {
  return vec4(DivideRn(numerator.x, denominator), DivideRn(numerator.y, denominator),
              DivideRn(numerator.z, denominator), DivideRn(numerator.w, denominator));
}

float SqrtRn(float value) {
  precise float root = sqrt(value);
  if (!(value > 0.0) || !IsInRefinableRange(value)) {
    return root;
  }
  precise float remainder = fma(-root, root, value);
  precise float half_reciprocal = 0.5 / root;
  precise float result = fma(remainder, half_reciprocal, root);
  return result;
}

#endif

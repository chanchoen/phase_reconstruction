#ifndef SPLAT_SH_BASIS_GLSL_
#define SPLAT_SH_BASIS_GLSL_

const float kBand0 = 0.28209479177387814;
const float kBand1 = 0.4886025119029199;
const float kBand2[5] = float[5](1.0925484305920792, -1.0925484305920792, 0.31539156525252005,
                                 -1.0925484305920792, 0.5462742152960396);
const float kBand3[7] = float[7](-0.5900435899266435, 2.890611442640554, -0.4570457994644658,
                                 0.3731763325901154, -0.4570457994644658, 1.445305721320277,
                                 -0.5900435899266435);

void ShBasisValues(vec3 d, int degree, out float basis[16]) {
  for (int index = 0; index < 16; ++index) {
    basis[index] = 0.0;
  }
  basis[0] = kBand0;
  if (degree < 1) {
    return;
  }
  const float x = d.x;
  const float y = d.y;
  const float z = d.z;
  precise float b1 = -kBand1 * y;
  precise float b2 = kBand1 * z;
  precise float b3 = -kBand1 * x;
  basis[1] = b1;
  basis[2] = b2;
  basis[3] = b3;
  if (degree < 2) {
    return;
  }
  precise float xx = x * x;
  precise float yy = y * y;
  precise float zz = z * z;
  precise float b4 = kBand2[0] * x * y;
  precise float b5 = kBand2[1] * y * z;
  precise float b6 = kBand2[2] * (2.0 * zz - xx - yy);
  precise float b7 = kBand2[3] * x * z;
  precise float b8 = kBand2[4] * (xx - yy);
  basis[4] = b4;
  basis[5] = b5;
  basis[6] = b6;
  basis[7] = b7;
  basis[8] = b8;
  if (degree < 3) {
    return;
  }
  precise float b9 = kBand3[0] * y * (3.0 * xx - yy);
  precise float b10 = kBand3[1] * x * y * z;
  precise float b11 = kBand3[2] * y * (4.0 * zz - xx - yy);
  precise float b12 = kBand3[3] * z * (2.0 * zz - 3.0 * xx - 3.0 * yy);
  precise float b13 = kBand3[4] * x * (4.0 * zz - xx - yy);
  precise float b14 = kBand3[5] * z * (xx - yy);
  precise float b15 = kBand3[6] * x * (xx - 3.0 * yy);
  basis[9] = b9;
  basis[10] = b10;
  basis[11] = b11;
  basis[12] = b12;
  basis[13] = b13;
  basis[14] = b14;
  basis[15] = b15;
}

#endif

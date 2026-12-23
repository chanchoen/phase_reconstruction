
struct GpuPhotometricLossParameters {
  int rows;
  int cols;
  float l1_weight;
  float dssim_weight;
  float l1_gradient_scale;
  float ssim_gradient_scale;
  float c1;
  float c2;
  float window[11];
  float l2_weight;
};

const int kWindowRadius = 5;

const int kTileRows = 16;
const int kThreadCols = 8;
const int kColsPerThread = 4;
const int kTileCols = kThreadCols * kColsPerThread;
const int kHaloCols = kTileCols + 2 * kWindowRadius;
const int kTileThreads = kTileRows * kThreadCols;

layout(push_constant, std430) uniform PhotometricLossConstants {
  GpuPhotometricLossParameters parameters;
}
constants;

#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_COMPOSITING_INPUT_CALCULATOR_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_COMPOSITING_INPUT_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_gpu_types.h"

namespace phase::infrastructure::splat {

class SplatCompositingInputCalculator {
 public:
  static SplatCompositingInput Run(const domain::splat::GaussianSet& gaussians,
                                   const domain::frame::PinholeCamera& camera,
                                   const domain::splat::RenderSettings& settings);

 private:
  struct DepthKeyedSplat {
    float depth = 0.0f;
    int gaussian_index = 0;
    float opacity_compensation = 0.0f;
    GpuSplat splat{};
  };

  static bool ProjectOne(const Eigen::MatrixXf& positions, const Eigen::MatrixXf& log_scales,
                         const Eigen::MatrixXf& rotations, const Eigen::VectorXf& logit_opacities,
                         const Eigen::MatrixXf& sh_coefficients, int sh_degree, Eigen::Index index,
                         const domain::frame::PinholeCamera& camera, int image_width,
                         int image_height, const Eigen::Vector3f& camera_center_world,
                         DepthKeyedSplat* projected);
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_COMPOSITING_INPUT_CALCULATOR_H_

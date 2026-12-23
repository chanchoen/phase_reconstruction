#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PROJECTION_CALCULATOR_WITH_EWA_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PROJECTION_CALCULATOR_WITH_EWA_H_

#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"

namespace phase::core::geometry {

class SplatProjectionCalculatorWithEwa {
 public:
  static std::vector<domain::splat::ProjectedSplat> Run(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings);

 private:
  struct GaussianRows {
    const Eigen::MatrixXf& positions;
    const Eigen::MatrixXf& log_scales;
    const Eigen::MatrixXf& rotations;
    const Eigen::VectorXf& logit_opacities;
    const Eigen::MatrixXf& sh_coefficients;
    int sh_degree;
    int image_width;
    int image_height;
    Eigen::Vector3f camera_center_world;
  };

  static domain::splat::ProjectedSplat ProjectOne(const GaussianRows& rows, Eigen::Index index,
                                                  const domain::frame::PinholeCamera& camera);
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PROJECTION_CALCULATOR_WITH_EWA_H_

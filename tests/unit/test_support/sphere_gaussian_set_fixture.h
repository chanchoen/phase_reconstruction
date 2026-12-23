#ifndef TEST_UNIT_TEST_SUPPORT_SPHERE_GAUSSIAN_SET_FIXTURE_H_
#define TEST_UNIT_TEST_SUPPORT_SPHERE_GAUSSIAN_SET_FIXTURE_H_

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/transform/opacity_logit_converter.h"
#include "domain/splat/gaussian_set.h"

namespace phase::test_support {

class SphereGaussianSetFixture {
 public:
  static domain::splat::GaussianSet Run(const std::vector<Eigen::Vector3f>& centers,
                                        const std::vector<float>& scales,
                                        const std::vector<float>& opacities) {
    if (scales.size() != centers.size() || opacities.size() != centers.size()) {
      throw std::invalid_argument("Each sphere needs its scale and opacity.");
    }
    domain::splat::GaussianSet gaussians;
    gaussians.set_sh_degree(0);
    const Eigen::Index count = static_cast<Eigen::Index>(centers.size());
    gaussians.positions().resize(count, 3);
    gaussians.log_scales().resize(count, 3);
    gaussians.rotations().resize(count, domain::splat::GaussianSet::kRotationColumnCount_);
    gaussians.logit_opacities().resize(count);
    gaussians.sh_coefficients() =
        Eigen::MatrixXf::Zero(count, domain::splat::GaussianSet::ShColumnCount(0));
    for (Eigen::Index row = 0; row < count; ++row) {
      const std::size_t index = static_cast<std::size_t>(row);
      gaussians.positions().row(row) = centers[index].transpose();
      gaussians.log_scales().row(row).setConstant(std::log(scales[index]));
      gaussians.rotations().row(row) << 1.0f, 0.0f, 0.0f, 0.0f;
      gaussians.logit_opacities()(row) =
          core::geometry::OpacityLogitConverter::ToLogit(opacities[index]);
    }
    return gaussians;
  }
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_SPHERE_GAUSSIAN_SET_FIXTURE_H_

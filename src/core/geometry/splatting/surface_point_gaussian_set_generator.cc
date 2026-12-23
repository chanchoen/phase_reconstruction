#include "core/geometry/splatting/surface_point_gaussian_set_generator.h"

#include <cmath>

#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"
#include "core/geometry/transform/opacity_logit_converter.h"

namespace phase::core::geometry {

domain::splat::GaussianSet SurfacePointGaussianSetGenerator::Run(const Eigen::MatrixXf& positions,
                                                                 const ColorMatrix& colors,
                                                                 float spacing) {
  domain::splat::GaussianSet gaussians;
  if (!IsValidInput(positions, spacing)) {
    return gaussians;
  }
  const Eigen::Index count = positions.rows();
  gaussians.set_sh_degree(0);
  gaussians.positions() = positions;
  gaussians.log_scales() = Eigen::MatrixXf::Constant(count, 3, std::log(spacing));
  gaussians.rotations() =
      Eigen::MatrixXf::Zero(count, domain::splat::GaussianSet::kRotationColumnCount_);
  gaussians.rotations().col(0).setOnes();
  gaussians.logit_opacities() =
      Eigen::VectorXf::Constant(count, OpacityLogitConverter::ToLogit(kOpacity_));
  gaussians.sh_coefficients() =
      Eigen::MatrixXf::Zero(count, domain::splat::GaussianSet::ShColumnCount(0));
  if (colors.rows() == count) {
    gaussians.sh_coefficients() =
        ((colors.cast<float>().array() / kColorScale_) - kGray_) /
        static_cast<float>(SphericalHarmonicsBasisCalculator::kDegreeZeroBasis_);
  }
  return gaussians;
}

bool SurfacePointGaussianSetGenerator::IsValidInput(const Eigen::MatrixXf& positions,
                                                    float spacing) {
  return positions.cols() == 3 && spacing > 0.0f && std::isfinite(spacing);
}

}  // namespace phase::core::geometry

#include "apps/library/reconstructed_gaussian_splats_converter.h"

#include <cstddef>

namespace phase::apps::library {

std::shared_ptr<const ReconstructedGaussianSplats> ReconstructedGaussianSplatsConverter::Run(
    const domain::splat::GaussianSet& gaussians) {
  const Eigen::VectorXf& logit_opacities = gaussians.logit_opacities();
  return std::make_shared<ReconstructedGaussianSplats>(
      gaussians.sh_degree(), CalculateRowValues(gaussians.positions()),
      CalculateRowValues(gaussians.log_scales()), CalculateRowValues(gaussians.rotations()),
      std::vector<float>(logit_opacities.data(), logit_opacities.data() + logit_opacities.size()),
      CalculateRowValues(gaussians.sh_coefficients()));
}

std::vector<float> ReconstructedGaussianSplatsConverter::CalculateRowValues(
    const Eigen::MatrixXf& matrix) {
  std::vector<float> values;
  values.reserve(static_cast<std::size_t>(matrix.size()));
  for (Eigen::Index row = 0; row < matrix.rows(); ++row) {
    for (Eigen::Index column = 0; column < matrix.cols(); ++column) {
      values.push_back(matrix(row, column));
    }
  }
  return values;
}

}  // namespace phase::apps::library

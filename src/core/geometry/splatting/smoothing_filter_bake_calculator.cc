#include "core/geometry/splatting/smoothing_filter_bake_calculator.h"

#include <cmath>
#include <stdexcept>

namespace phase::core::geometry {
void SmoothingFilterBakeCalculator::Run(std::span<const float> variances,
                                        domain::splat::GaussianSet* gaussians) {
  if (gaussians == nullptr ||
      static_cast<Eigen::Index>(variances.size()) != gaussians->log_scales().rows()) {
    throw std::invalid_argument("The smoothing filter needs one variance per Gaussian.");
  }
  Eigen::MatrixXf& log_scales = gaussians->log_scales();
  Eigen::VectorXf& logit_opacities = gaussians->logit_opacities();
  for (Eigen::Index row = 0; row < log_scales.rows(); ++row) {
    const double variance = variances[static_cast<std::size_t>(row)];
    if (!(variance > 0.0)) {
      continue;
    }
    double log_compensation = 0.0;
    for (Eigen::Index axis = 0; axis < log_scales.cols(); ++axis) {
      const double log_scale = log_scales(row, axis);
      const double growth = 0.5 * std::log1p(variance * std::exp(-2.0 * log_scale));
      log_scales(row, axis) = static_cast<float>(log_scale + growth);
      log_compensation -= growth;
    }
    const double logit = logit_opacities(row);
    const double log_sigmoid =
        logit < 0.0 ? logit - std::log1p(std::exp(logit)) : -std::log1p(std::exp(-logit));
    const double log_opacity = log_compensation + log_sigmoid;
    const double opacity = std::exp(log_opacity);
    if (opacity < 1.0) {
      logit_opacities(row) = static_cast<float>(log_opacity - std::log1p(-opacity));
    }
  }
}

}  // namespace phase::core::geometry

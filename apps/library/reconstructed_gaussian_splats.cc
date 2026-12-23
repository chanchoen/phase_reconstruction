#include "phase/reconstructed_gaussian_splats.h"

#include <stdexcept>
#include <utility>

namespace phase {

ReconstructedGaussianSplats::ReconstructedGaussianSplats(int sh_degree,
                                                         std::vector<float> positions,
                                                         std::vector<float> log_scales,
                                                         std::vector<float> rotations,
                                                         std::vector<float> logit_opacities,
                                                         std::vector<float> sh_coefficients)
    : sh_degree_(sh_degree),
      positions_(std::move(positions)),
      log_scales_(std::move(log_scales)),
      rotations_(std::move(rotations)),
      logit_opacities_(std::move(logit_opacities)),
      sh_coefficients_(std::move(sh_coefficients)) {
  if (!IsConsistent()) {
    throw std::invalid_argument("The values do not describe one set of Gaussians.");
  }
}

std::size_t ReconstructedGaussianSplats::size() const {
  return logit_opacities_.size();
}

int ReconstructedGaussianSplats::sh_degree() const {
  return sh_degree_;
}

const std::vector<float>& ReconstructedGaussianSplats::positions() const {
  return positions_;
}

const std::vector<float>& ReconstructedGaussianSplats::log_scales() const {
  return log_scales_;
}

const std::vector<float>& ReconstructedGaussianSplats::rotations() const {
  return rotations_;
}

const std::vector<float>& ReconstructedGaussianSplats::logit_opacities() const {
  return logit_opacities_;
}

const std::vector<float>& ReconstructedGaussianSplats::sh_coefficients() const {
  return sh_coefficients_;
}

bool ReconstructedGaussianSplats::IsConsistent() const {
  if (sh_degree_ < 0 || sh_degree_ > kMaxShDegree_) {
    return false;
  }
  const std::size_t count = logit_opacities_.size();
  const std::size_t sh_value_count = kColorChannelCount_ *
                                     static_cast<std::size_t>(sh_degree_ + 1) *
                                     static_cast<std::size_t>(sh_degree_ + 1);
  return positions_.size() == count * kPositionValueCount_ &&
         log_scales_.size() == count * kScaleValueCount_ &&
         rotations_.size() == count * kRotationValueCount_ &&
         sh_coefficients_.size() == count * sh_value_count;
}

}  // namespace phase

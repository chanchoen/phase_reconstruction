#include "core/ports/reconstruction/depth_estimator.h"

#include <stdexcept>

namespace phase::core::ports {

const Eigen::MatrixXf& EstimatedDepth::depth() const {
  return depth_;
}

Eigen::MatrixXf& EstimatedDepth::depth() {
  return depth_;
}

void EstimatedDepth::set_depth(const Eigen::MatrixXf& depth) {
  depth_ = depth;
}

const Eigen::MatrixXf& EstimatedDepth::confidence() const {
  return confidence_;
}

Eigen::MatrixXf& EstimatedDepth::confidence() {
  return confidence_;
}

void EstimatedDepth::set_confidence(const Eigen::MatrixXf& confidence) {
  confidence_ = confidence;
}

std::vector<EstimatedDepth> DepthEstimator::Estimate(
    const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images) {
  if (!HasValidImages(images)) {
    throw std::invalid_argument("The depth estimator cannot read an empty image.");
  }
  return EstimateBackend(images);
}

bool DepthEstimator::HasValidImages(
    const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images) {
  for (const auto& image : images) {
    if (image == nullptr || !image->IsValid()) {
      return false;
    }
  }
  return true;
}

}  // namespace phase::core::ports

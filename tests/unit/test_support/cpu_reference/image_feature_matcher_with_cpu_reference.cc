#include "test_support/cpu_reference/image_feature_matcher_with_cpu_reference.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace phase::infrastructure::sfm {

std::vector<domain::sfm::ViewGraphPair> ImageFeatureMatcherWithCpuReference::Run(
    const std::vector<domain::sfm::ImageFeatures>& features,
    const std::vector<domain::sfm::ViewGraphPair>& pairs,
    std::shared_ptr<core::ports::ProgressReporter> progress_reporter, std::stop_token stop_token) {
  for (const auto& image_features : features) {
    if (!image_features.IsValid()) {
      throw std::invalid_argument("An image has descriptors that do not match its keypoints.");
    }
  }
  std::vector<domain::sfm::ViewGraphPair> matched = pairs;
  progress_reporter->Report(0.0f);
  for (std::size_t pair = 0; pair < matched.size() && !stop_token.stop_requested(); ++pair) {
    if (matched[pair].first_image() >= features.size() ||
        matched[pair].second_image() >= features.size() ||
        matched[pair].first_image() == matched[pair].second_image()) {
      throw std::invalid_argument("An image pair names an image outside the feature list.");
    }
    const domain::sfm::ImageFeatures& first = features[matched[pair].first_image()];
    const domain::sfm::ImageFeatures& second = features[matched[pair].second_image()];
    const std::vector<std::uint32_t> forward = BestTargets(first, second);
    const std::vector<std::uint32_t> backward = BestTargets(second, first);
    std::vector<std::uint32_t> mutual;
    for (std::uint32_t query = 0; query < forward.size(); ++query) {
      if (forward[query] != kNoMatch_ && backward[forward[query]] == query) {
        mutual.push_back(query);
        mutual.push_back(forward[query]);
      }
    }
    matched[pair].matches().resize(static_cast<Eigen::Index>(mutual.size() / 2), 2);
    for (Eigen::Index match = 0; match < matched[pair].matches().rows(); ++match) {
      matched[pair].matches()(match, 0) = mutual[static_cast<std::size_t>(2 * match)];
      matched[pair].matches()(match, 1) = mutual[static_cast<std::size_t>(2 * match + 1)];
    }
    progress_reporter->ReportSteps(pair + 1, matched.size());
  }
  return matched;
}

std::vector<std::uint32_t> ImageFeatureMatcherWithCpuReference::BestTargets(
    const domain::sfm::ImageFeatures& queries, const domain::sfm::ImageFeatures& targets) {
  const float squared_norm =
      domain::sfm::ImageFeatures::kDescriptorNorm_ * domain::sfm::ImageFeatures::kDescriptorNorm_;
  const Eigen::MatrixXf dot_products =
      queries.descriptors().cast<float>() * targets.descriptors().cast<float>().transpose();
  std::vector<std::uint32_t> best_targets(static_cast<std::size_t>(dot_products.rows()), kNoMatch_);
  for (Eigen::Index query = 0; query < dot_products.rows(); ++query) {
    std::uint32_t best_target = kNoMatch_;
    float best = 0.0f;
    float second = 0.0f;
    for (Eigen::Index target = 0; target < dot_products.cols(); ++target) {
      const float dot_product = dot_products(query, target);
      if (dot_product > best) {
        second = best;
        best = dot_product;
        best_target = static_cast<std::uint32_t>(target);
      } else if (dot_product > second) {
        second = dot_product;
      }
    }
    if (best_target == kNoMatch_) {
      continue;
    }
    const float best_distance = std::acos(std::min(best / squared_norm, 1.0f));
    const float second_distance = std::acos(std::min(second / squared_norm, 1.0f));
    if (best_distance <= kMaxDistance_ && best_distance < kMaxDistanceRatio_ * second_distance) {
      best_targets[static_cast<std::size_t>(query)] = best_target;
    }
  }
  return best_targets;
}

}  // namespace phase::infrastructure::sfm

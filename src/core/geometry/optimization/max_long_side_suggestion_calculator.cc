#include "core/geometry/optimization/max_long_side_suggestion_calculator.h"

#include <algorithm>
#include <cmath>

#include "core/geometry/optimization/optimization_memory_estimate_calculator.h"
#include "domain/frame/optimization_view.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

std::size_t MaxLongSideSuggestion::required_bytes() const {
  return required_bytes_;
}

void MaxLongSideSuggestion::set_required_bytes(std::size_t required_bytes) {
  required_bytes_ = required_bytes;
}

bool MaxLongSideSuggestion::fits() const {
  return fits_;
}

void MaxLongSideSuggestion::set_fits(bool fits) {
  fits_ = fits;
}

int MaxLongSideSuggestion::suggested_max_long_side() const {
  return suggested_max_long_side_;
}

void MaxLongSideSuggestion::set_suggested_max_long_side(int suggested_max_long_side) {
  suggested_max_long_side_ = suggested_max_long_side;
}

MaxLongSideSuggestion MaxLongSideSuggestionCalculator::Run(
    const std::vector<std::pair<int, int>>& source_sizes, int max_long_side,
    std::size_t gaussian_count, int sh_degree, std::size_t view_cache_budget_bytes,
    const domain::splat::SplatRasterizerMemoryBudget& budget) {
  MaxLongSideSuggestion suggestion;
  if (source_sizes.empty()) {
    return suggestion;
  }
  const std::size_t required_bytes = RequiredBytes(source_sizes, max_long_side, gaussian_count,
                                                   sh_degree, view_cache_budget_bytes, budget);
  suggestion.set_required_bytes(required_bytes);
  if (budget.bytes() == 0 || required_bytes <= budget.bytes()) {
    return suggestion;
  }
  suggestion.set_fits(false);
  int largest_source_side = 0;
  for (const auto& size : source_sizes) {
    largest_source_side = std::max({largest_source_side, size.first, size.second});
  }
  const int requested =
      max_long_side > 0 ? std::min(max_long_side, largest_source_side) : largest_source_side;
  for (const auto& candidate : kLongSides_) {
    if (candidate >= requested) {
      continue;
    }
    if (RequiredBytes(source_sizes, candidate, gaussian_count, sh_degree, view_cache_budget_bytes,
                      budget) <= budget.bytes()) {
      suggestion.set_suggested_max_long_side(candidate);
      break;
    }
  }
  return suggestion;
}

std::size_t MaxLongSideSuggestionCalculator::RequiredBytes(
    const std::vector<std::pair<int, int>>& source_sizes, int max_long_side,
    std::size_t gaussian_count, int sh_degree, std::size_t view_cache_budget_bytes,
    const domain::splat::SplatRasterizerMemoryBudget& budget) {
  domain::splat::GaussianSet stub;
  stub.set_sh_degree(sh_degree);
  const Eigen::Index sh_columns = domain::splat::GaussianSet::ShColumnCount(sh_degree);
  stub.positions() = Eigen::MatrixXf::Zero(1, 3);
  stub.log_scales() = Eigen::MatrixXf::Zero(1, 3);
  stub.rotations() = Eigen::MatrixXf::Zero(1, domain::splat::GaussianSet::kRotationColumnCount_);
  stub.logit_opacities() = Eigen::VectorXf::Zero(1);
  stub.sh_coefficients() = Eigen::MatrixXf::Zero(1, sh_columns);
  domain::splat::OptimizationSettings settings;
  settings.set_max_gaussian_count(
      static_cast<int>(std::min<std::size_t>(gaussian_count, kMaxGaussianCount_)));
  OptimizationMemoryBackend backend;
  backend.set_tile_entry_bytes_bound(budget.tile_entry_bytes_bound());
  OptimizationMemoryEstimate estimate = OptimizationMemoryEstimateCalculator::Run(
      stub, std::vector<domain::frame::OptimizationView>(), settings, backend);

  std::size_t largest_pixels = 0;
  std::size_t code_bytes = 0;
  for (const auto& size : source_sizes) {
    double width = size.first;
    double height = size.second;
    const int long_side = std::max(size.first, size.second);
    if (max_long_side > 0 && long_side > max_long_side) {
      const double scale = static_cast<double>(max_long_side) / static_cast<double>(long_side);
      width = std::max(1.0, static_cast<double>(std::lround(width * scale)));
      height = std::max(1.0, static_cast<double>(std::lround(height * scale)));
    }
    const std::size_t pixels = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    largest_pixels = std::max(largest_pixels, pixels);
    code_bytes += pixels * 3;
  }
  using Calculator = OptimizationMemoryEstimateCalculator;
  estimate.set_view_bytes(std::min(code_bytes, view_cache_budget_bytes) +
                          largest_pixels * Calculator::kTargetBytesPerPixel_);
  estimate.set_host_render_bytes(largest_pixels * Calculator::kHostBytesPerPixel_);
  estimate.set_device_render_bytes(largest_pixels * Calculator::kDeviceBytesPerPixel_ +
                                   Calculator::kContributionBandBytes_ +
                                   largest_pixels * Calculator::kDeviceLossBytesPerPixel_);
  return estimate.RequiredBytes(budget.covers_host_memory());
}

}  // namespace phase::core::geometry

#include "core/module/reconstruction/training/max_long_side_advisor.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>

#include "core/geometry/image/long_side_limit_size_calculator.h"
#include "core/geometry/optimization/max_long_side_suggestion_calculator.h"
#include "core/geometry/splatting/gaussian_set_initializer_with_sfm_points.h"
#include "core/module/input/stored_long_side_calculator.h"
#include "domain/frame/stored_image_size_policy.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::module {

bool MaxLongSideAdvice::fits() const {
  return fits_;
}

void MaxLongSideAdvice::set_fits(bool fits) {
  fits_ = fits;
}

std::size_t MaxLongSideAdvice::view_count() const {
  return view_count_;
}

void MaxLongSideAdvice::set_view_count(std::size_t view_count) {
  view_count_ = view_count;
}

int MaxLongSideAdvice::max_long_side() const {
  return max_long_side_;
}

void MaxLongSideAdvice::set_max_long_side(int max_long_side) {
  max_long_side_ = max_long_side;
}

std::size_t MaxLongSideAdvice::gaussian_count() const {
  return gaussian_count_;
}

void MaxLongSideAdvice::set_gaussian_count(std::size_t gaussian_count) {
  gaussian_count_ = gaussian_count;
}

long long MaxLongSideAdvice::required_mebibytes() const {
  return required_mebibytes_;
}

void MaxLongSideAdvice::set_required_mebibytes(long long required_mebibytes) {
  required_mebibytes_ = required_mebibytes;
}

long long MaxLongSideAdvice::budget_mebibytes() const {
  return budget_mebibytes_;
}

void MaxLongSideAdvice::set_budget_mebibytes(long long budget_mebibytes) {
  budget_mebibytes_ = budget_mebibytes;
}

int MaxLongSideAdvice::suggested_max_long_side() const {
  return suggested_max_long_side_;
}

void MaxLongSideAdvice::set_suggested_max_long_side(int suggested_max_long_side) {
  suggested_max_long_side_ = suggested_max_long_side;
}

std::optional<MaxLongSideAdvice> MaxLongSideAdvisor::Run(
    const domain::frame::SparseModel& model, int max_long_side,
    const cache::ViewImageCache* view_image_cache,
    const ports::SplatTrainingRasterizer* rasterizer) {
  if (rasterizer == nullptr) {
    return std::nullopt;
  }
  const std::vector<std::pair<int, int>> sizes = SourceSizes(model);
  const std::size_t view_budget = view_image_cache != nullptr
                                      ? view_image_cache->budget_bytes()
                                      : std::numeric_limits<std::size_t>::max();
  const domain::splat::SplatRasterizerMemoryBudget budget = rasterizer->memory_budget();
  MaxLongSideAdvice advice;
  advice.set_view_count(sizes.size());
  advice.set_max_long_side(StoredLongSideCalculator::Run(max_long_side));
  advice.set_gaussian_count(std::max(
      static_cast<std::size_t>(model.point_positions().rows()),
      static_cast<std::size_t>(domain::splat::OptimizationSettings::kDefaultMaxGaussianCount_)));
  const geometry::SfmPointInitializationOptions initialization;
  const geometry::MaxLongSideSuggestion suggestion = geometry::MaxLongSideSuggestionCalculator::Run(
      sizes, max_long_side, advice.gaussian_count(), initialization.sh_degree(), view_budget,
      budget);
  advice.set_fits(suggestion.fits());
  advice.set_required_mebibytes(
      static_cast<long long>(static_cast<double>(suggestion.required_bytes()) / kMebibyte_));
  advice.set_budget_mebibytes(
      static_cast<long long>(static_cast<double>(budget.bytes()) / kMebibyte_));
  advice.set_suggested_max_long_side(suggestion.suggested_max_long_side());
  return advice;
}

std::vector<std::pair<int, int>> MaxLongSideAdvisor::SourceSizes(
    const domain::frame::SparseModel& model) {
  std::vector<std::pair<int, int>> sizes;
  const std::vector<domain::frame::SparseImage>& images = model.images();
  const std::map<std::uint32_t, domain::frame::SparseCamera>& cameras = model.cameras();
  sizes.reserve(images.size());
  for (const auto& image : images) {
    const std::map<std::uint32_t, domain::frame::SparseCamera>::const_iterator camera =
        cameras.find(image.camera_id());
    if (camera != cameras.end()) {
      sizes.push_back(geometry::LongSideLimitSizeCalculator::Run(
          static_cast<int>(camera->second.width()), static_cast<int>(camera->second.height()),
          domain::frame::StoredImageSizePolicy::kMaxLongSide_));
    }
  }
  return sizes;
}

}  // namespace phase::core::module

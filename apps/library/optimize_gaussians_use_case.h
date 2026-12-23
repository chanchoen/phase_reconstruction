#ifndef APPS_LIBRARY_OPTIMIZE_GAUSSIANS_USE_CASE_H_
#define APPS_LIBRARY_OPTIMIZE_GAUSSIANS_USE_CASE_H_

#include <cstddef>
#include <memory>
#include <stop_token>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/splat_rasterizer_factory.h"
#include "domain/frame/optimization_view.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/optimization_settings.h"

namespace phase::apps::library {

class OptimizeGaussiansUseCase {
 public:
  static std::shared_ptr<const domain::splat::GaussianSet> Run(
      domain::splat::OptimizationQuality quality, std::size_t iterations_per_view,
      const domain::splat::GaussianSet& initial,
      const std::vector<domain::frame::OptimizationView>& views,
      core::ports::SplatRasterizerFactory& rasterizer_factory,
      std::shared_ptr<core::cache::ViewImageCache> view_image_cache,
      std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token);

  static constexpr const char* kNoDeviceMessage_ =
      "No Vulkan device meets the training baseline (Vulkan 1.3 with 32-wide compute subgroups).";
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_OPTIMIZE_GAUSSIANS_USE_CASE_H_

#include "core/module/reconstruction/view_loading/optimization_view_loading_options.h"

#include <utility>

namespace phase::core::module {

int OptimizationViewLoadingOptions::max_long_side() const {
  return max_long_side_;
}

void OptimizationViewLoadingOptions::set_max_long_side(int max_long_side) {
  max_long_side_ = max_long_side;
}

UndistortionMode OptimizationViewLoadingOptions::undistort() const {
  return undistort_;
}

void OptimizationViewLoadingOptions::set_undistort(UndistortionMode undistort) {
  undistort_ = undistort;
}

bool OptimizationViewLoadingOptions::reads_upright() const {
  return reads_upright_;
}

void OptimizationViewLoadingOptions::set_reads_upright(bool reads_upright) {
  reads_upright_ = reads_upright;
}

const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
OptimizationViewLoadingOptions::stored_images() const {
  return stored_images_;
}

void OptimizationViewLoadingOptions::set_stored_images(
    const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
        stored_images) {
  stored_images_ = stored_images;
}

const std::shared_ptr<cache::ViewImageCache>& OptimizationViewLoadingOptions::view_image_cache()
    const {
  return view_image_cache_;
}

void OptimizationViewLoadingOptions::set_view_image_cache(
    std::shared_ptr<cache::ViewImageCache> view_image_cache) {
  view_image_cache_ = std::move(view_image_cache);
}

}  // namespace phase::core::module

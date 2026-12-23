#ifndef CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_OPTIMIZATION_VIEW_LOADING_OPTIONS_H_
#define CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_OPTIMIZATION_VIEW_LOADING_OPTIONS_H_

#include <filesystem>
#include <map>
#include <memory>
#include <string>

#include "core/cache/view_image_cache.h"
#include "domain/frame/stored_image_size_policy.h"

namespace phase::core::module {

enum class UndistortionMode { kAuto, kOff };

class OptimizationViewLoadingOptions {
 public:
  int max_long_side() const;
  void set_max_long_side(int max_long_side);
  UndistortionMode undistort() const;
  void set_undistort(UndistortionMode undistort);
  bool reads_upright() const;
  void set_reads_upright(bool reads_upright);
  const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
  stored_images() const;
  void set_stored_images(
      const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
          stored_images);
  const std::shared_ptr<cache::ViewImageCache>& view_image_cache() const;
  void set_view_image_cache(std::shared_ptr<cache::ViewImageCache> view_image_cache);

  static constexpr int kDefaultMaxLongSide_ = domain::frame::StoredImageSizePolicy::kMaxLongSide_;

 private:
  int max_long_side_ = kDefaultMaxLongSide_;
  UndistortionMode undistort_ = UndistortionMode::kAuto;
  bool reads_upright_ = false;
  std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>> stored_images_;
  std::shared_ptr<cache::ViewImageCache> view_image_cache_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_OPTIMIZATION_VIEW_LOADING_OPTIONS_H_

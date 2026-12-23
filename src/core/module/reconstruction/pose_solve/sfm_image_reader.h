#ifndef CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_SFM_IMAGE_READER_H_
#define CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_SFM_IMAGE_READER_H_

#include <map>
#include <memory>
#include <string>

#include "core/cache/view_image_cache.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/view_image_source.h"

namespace phase::core::module {

class SfmImages {
 public:
  const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
  stored_images() const;
  void set_stored_images(
      const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
          stored_images);
  const std::shared_ptr<cache::ViewImageCache>& view_image_cache() const;
  void set_view_image_cache(std::shared_ptr<cache::ViewImageCache> view_image_cache);

 private:
  std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>> stored_images_;
  std::shared_ptr<cache::ViewImageCache> view_image_cache_;
};

class SfmImageReader {
 public:
  static std::shared_ptr<const domain::frame::RgbImage> Run(const SfmImages& images,
                                                            const std::string& name);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_SFM_IMAGE_READER_H_

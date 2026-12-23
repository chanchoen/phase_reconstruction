#include "core/module/reconstruction/pose_solve/sfm_image_reader.h"

#include <utility>

#include "core/io/image/image_orientation_converter.h"

namespace phase::core::module {

const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
SfmImages::stored_images() const {
  return stored_images_;
}

void SfmImages::set_stored_images(
    const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
        stored_images) {
  stored_images_ = stored_images;
}

const std::shared_ptr<cache::ViewImageCache>& SfmImages::view_image_cache() const {
  return view_image_cache_;
}

void SfmImages::set_view_image_cache(std::shared_ptr<cache::ViewImageCache> view_image_cache) {
  view_image_cache_ = std::move(view_image_cache);
}

std::shared_ptr<const domain::frame::RgbImage> SfmImageReader::Run(const SfmImages& images,
                                                                   const std::string& name) {
  const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>::const_iterator
      stored = images.stored_images().find(name);
  if (stored == images.stored_images().end() || stored->second == nullptr ||
      images.view_image_cache() == nullptr) {
    return nullptr;
  }
  std::shared_ptr<const domain::frame::RgbImage> codes =
      images.view_image_cache()->Read(stored->second);
  if (codes == nullptr || stored->second->orientation() == 1) {
    return codes;
  }
  return std::make_shared<const domain::frame::RgbImage>(
      io::ImageOrientationConverter::Run(*codes, stored->second->orientation()));
}

}  // namespace phase::core::module

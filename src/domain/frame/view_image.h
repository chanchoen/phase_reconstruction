#ifndef DOMAIN_FRAME_VIEW_IMAGE_H_
#define DOMAIN_FRAME_VIEW_IMAGE_H_

#include <cstddef>
#include <memory>

#include "domain/frame/rgb_image.h"
#include "domain/frame/view_image_source.h"

namespace phase::domain::frame {

class ViewImage {
 public:
  bool IsValid() const;
  bool HasSize(int expected_width, int expected_height) const;
  std::size_t ResidentBytes() const;

  int width() const;
  void set_width(int width);
  int height() const;
  void set_height(int height);
  const std::shared_ptr<const RgbImage>& codes() const;
  void set_codes(std::shared_ptr<const RgbImage> codes);
  const std::shared_ptr<const ViewImageSource>& source() const;
  void set_source(std::shared_ptr<const ViewImageSource> source);

 private:
  int width_ = 0;
  int height_ = 0;
  std::shared_ptr<const RgbImage> codes_;
  std::shared_ptr<const ViewImageSource> source_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_VIEW_IMAGE_H_

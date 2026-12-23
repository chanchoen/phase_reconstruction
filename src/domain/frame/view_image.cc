#include "domain/frame/view_image.h"

#include <utility>

namespace phase::domain::frame {

bool ViewImage::IsValid() const {
  if (width_ < 0 || height_ < 0) {
    return false;
  }
  const bool is_empty = width_ == 0 || height_ == 0;
  if (is_empty) {
    return codes_ == nullptr && source_ == nullptr;
  }
  if (codes_ != nullptr &&
      (!codes_->IsValid() || codes_->width() != width_ || codes_->height() != height_)) {
    return false;
  }
  if (source_ != nullptr &&
      (!source_->IsValid() || source_->width() != width_ || source_->height() != height_)) {
    return false;
  }
  return codes_ != nullptr || source_ != nullptr;
}

bool ViewImage::HasSize(int expected_width, int expected_height) const {
  return width_ == expected_width && height_ == expected_height;
}

std::size_t ViewImage::ResidentBytes() const {
  return codes_ != nullptr ? codes_->pixels().size() : 0;
}

int ViewImage::width() const {
  return width_;
}

void ViewImage::set_width(int width) {
  width_ = width;
}

int ViewImage::height() const {
  return height_;
}

void ViewImage::set_height(int height) {
  height_ = height;
}

const std::shared_ptr<const RgbImage>& ViewImage::codes() const {
  return codes_;
}

void ViewImage::set_codes(std::shared_ptr<const RgbImage> codes) {
  codes_ = std::move(codes);
}

const std::shared_ptr<const ViewImageSource>& ViewImage::source() const {
  return source_;
}

void ViewImage::set_source(std::shared_ptr<const ViewImageSource> source) {
  source_ = std::move(source);
}

}  // namespace phase::domain::frame

#include "domain/frame/rgb_image.h"

namespace phase::domain::frame {

bool RgbImage::IsValid() const {
  return width_ > 0 && height_ > 0 &&
         pixels_.size() ==
             static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_) * kChannelCount_;
}

int RgbImage::width() const {
  return width_;
}

void RgbImage::set_width(int width) {
  width_ = width;
}

int RgbImage::height() const {
  return height_;
}

void RgbImage::set_height(int height) {
  height_ = height;
}

const std::vector<std::uint8_t>& RgbImage::pixels() const {
  return pixels_;
}

std::vector<std::uint8_t>& RgbImage::pixels() {
  return pixels_;
}

void RgbImage::set_pixels(const std::vector<std::uint8_t>& pixels) {
  pixels_ = pixels;
}

}  // namespace phase::domain::frame

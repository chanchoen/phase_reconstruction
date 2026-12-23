#include "phase/decoded_image.h"

namespace phase {

int DecodedImage::width() const {
  return width_;
}

void DecodedImage::set_width(int width) {
  width_ = width;
}

int DecodedImage::height() const {
  return height_;
}

void DecodedImage::set_height(int height) {
  height_ = height;
}

const std::vector<std::uint8_t>& DecodedImage::pixels() const {
  return pixels_;
}

std::vector<std::uint8_t>& DecodedImage::pixels() {
  return pixels_;
}

void DecodedImage::set_pixels(const std::vector<std::uint8_t>& pixels) {
  pixels_ = pixels;
}

}  // namespace phase

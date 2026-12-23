#ifndef TEST_UNIT_CORE_SUPPORT_IMAGE_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_SUPPORT_IMAGE_TEST_SUPPORT_H_

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
#include <system_error>
#include <vector>

#include "domain/frame/rgb_image.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::io::test_support {

using ::phase::test_support::ScopedTempDirectory;

inline domain::frame::RgbImage MakeGradientImage(int width, int height) {
  domain::frame::RgbImage image;
  image.set_width(width);
  image.set_height(height);
  std::vector<std::uint8_t>& pixels = image.pixels();
  pixels.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
  for (int row = 0; row < height; ++row) {
    for (int column = 0; column < width; ++column) {
      const std::size_t offset = (static_cast<std::size_t>(row) * static_cast<std::size_t>(width) +
                                  static_cast<std::size_t>(column)) *
                                 3;
      pixels[offset] = static_cast<std::uint8_t>((column * 255) / std::max(1, width - 1));
      pixels[offset + 1] = static_cast<std::uint8_t>((row * 255) / std::max(1, height - 1));
      pixels[offset + 2] = static_cast<std::uint8_t>((row * 31 + column * 17) % 256);
    }
  }
  return image;
}

}  // namespace phase::core::io::test_support

#endif  // TEST_UNIT_CORE_SUPPORT_IMAGE_TEST_SUPPORT_H_

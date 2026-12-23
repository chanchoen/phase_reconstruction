#include "core/geometry/image/rgb_image_quarter_turn_calculator.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace phase::core::geometry {

domain::frame::RgbImage RgbImageQuarterTurnCalculator::Run(const domain::frame::RgbImage& image,
                                                           int clockwise_turns) {
  const int turns = NormalizeTurns(clockwise_turns);
  if (turns == 0 || !image.IsValid()) {
    return image;
  }
  const int width = image.width();
  const int height = image.height();
  const std::vector<std::uint8_t>& pixels = image.pixels();
  domain::frame::RgbImage turned;
  turned.set_width(turns == 2 ? width : height);
  turned.set_height(turns == 2 ? height : width);
  std::vector<std::uint8_t>& turned_pixels = turned.pixels();
  turned_pixels.resize(pixels.size());
  const std::size_t channels = domain::frame::RgbImage::kChannelCount_;
  for (int row = 0; row < height; ++row) {
    for (int column = 0; column < width; ++column) {
      const std::size_t source = (static_cast<std::size_t>(row) * static_cast<std::size_t>(width) +
                                  static_cast<std::size_t>(column)) *
                                 channels;
      std::copy_n(pixels.begin() + static_cast<std::ptrdiff_t>(source), channels,
                  turned_pixels.begin() + static_cast<std::ptrdiff_t>(CalculateTargetOffset(
                                              width, height, turns, row, column)));
    }
  }
  return turned;
}

int RgbImageQuarterTurnCalculator::NormalizeTurns(int clockwise_turns) {
  return ((clockwise_turns % kTurnsPerRevolution_) + kTurnsPerRevolution_) % kTurnsPerRevolution_;
}

std::size_t RgbImageQuarterTurnCalculator::CalculateTargetOffset(int width, int height, int turns,
                                                                 int row, int column) {
  int target_row = height - 1 - row;
  int target_column = width - 1 - column;
  int target_width = width;
  if (turns == 1) {
    target_row = column;
    target_column = height - 1 - row;
    target_width = height;
  } else if (turns == 3) {
    target_row = width - 1 - column;
    target_column = row;
    target_width = height;
  }
  return (static_cast<std::size_t>(target_row) * static_cast<std::size_t>(target_width) +
          static_cast<std::size_t>(target_column)) *
         domain::frame::RgbImage::kChannelCount_;
}

}  // namespace phase::core::geometry

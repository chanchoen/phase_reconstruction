#ifndef CORE_GEOMETRY_IMAGE_RGB_IMAGE_QUARTER_TURN_CALCULATOR_H_
#define CORE_GEOMETRY_IMAGE_RGB_IMAGE_QUARTER_TURN_CALCULATOR_H_

#include <cstddef>

#include "domain/frame/rgb_image.h"

namespace phase::core::geometry {

class RgbImageQuarterTurnCalculator {
 public:
  static domain::frame::RgbImage Run(const domain::frame::RgbImage& image, int clockwise_turns);

 private:
  static int NormalizeTurns(int clockwise_turns);
  static std::size_t CalculateTargetOffset(int width, int height, int turns, int row, int column);

  static constexpr int kTurnsPerRevolution_ = 4;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_RGB_IMAGE_QUARTER_TURN_CALCULATOR_H_

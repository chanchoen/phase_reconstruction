#include "core/geometry/image/rgb_image_quarter_turn_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace phase::core::geometry {

class RgbImageQuarterTurnCalculatorTest : public ::testing::Test {
 protected:
  static domain::frame::RgbImage MakeImage() {
    domain::frame::RgbImage image;
    image.set_width(kWidth_);
    image.set_height(kHeight_);
    std::vector<std::uint8_t>& pixels = image.pixels();
    for (std::uint8_t value = 0; value < kWidth_ * kHeight_; ++value) {
      pixels.insert(pixels.end(), {value, value, value});
    }
    return image;
  }

  static std::vector<std::uint8_t> Reds(const domain::frame::RgbImage& image) {
    std::vector<std::uint8_t> reds;
    const std::vector<std::uint8_t>& pixels = image.pixels();
    for (std::size_t offset = 0; offset < pixels.size();
         offset += domain::frame::RgbImage::kChannelCount_) {
      reds.push_back(pixels[offset]);
    }
    return reds;
  }

  static constexpr int kWidth_ = 3;
  static constexpr int kHeight_ = 2;
};

TEST_F(RgbImageQuarterTurnCalculatorTest, TurnsClockwiseByQuarters) {
  const domain::frame::RgbImage image = MakeImage();
  const domain::frame::RgbImage once = RgbImageQuarterTurnCalculator::Run(image, 1);
  EXPECT_EQ(once.width(), 2);
  EXPECT_EQ(once.height(), 3);
  EXPECT_EQ(Reds(once), (std::vector<std::uint8_t>{3, 0, 4, 1, 5, 2}));
  const domain::frame::RgbImage twice = RgbImageQuarterTurnCalculator::Run(image, 2);
  EXPECT_EQ(twice.width(), 3);
  EXPECT_EQ(twice.height(), 2);
  EXPECT_EQ(Reds(twice), (std::vector<std::uint8_t>{5, 4, 3, 2, 1, 0}));
  const domain::frame::RgbImage thrice = RgbImageQuarterTurnCalculator::Run(image, 3);
  EXPECT_EQ(thrice.width(), 2);
  EXPECT_EQ(thrice.height(), 3);
  EXPECT_EQ(Reds(thrice), (std::vector<std::uint8_t>{2, 5, 1, 4, 0, 3}));
}

TEST_F(RgbImageQuarterTurnCalculatorTest, FullAndNegativeTurnsWrapAround) {
  const domain::frame::RgbImage image = MakeImage();
  EXPECT_EQ(Reds(RgbImageQuarterTurnCalculator::Run(image, 4)), Reds(image));
  EXPECT_EQ(Reds(RgbImageQuarterTurnCalculator::Run(image, -1)),
            Reds(RgbImageQuarterTurnCalculator::Run(image, 3)));
}

}  // namespace phase::core::geometry

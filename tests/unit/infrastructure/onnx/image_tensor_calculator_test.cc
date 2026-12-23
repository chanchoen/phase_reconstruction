#include "infrastructure/onnx/image_tensor_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

namespace phase::infrastructure::onnx {

using domain::frame::RgbImage;

struct ImageTensorCalculatorTest {
  static constexpr float kTolerance_ = 1e-5f;
};

static ImageTensorSettings Unnormalized(int width, int height) {
  ImageTensorSettings settings;
  settings.set_width(width);
  settings.set_height(height);
  settings.set_mean({0.0f, 0.0f, 0.0f});
  settings.set_standard_deviation({1.0f, 1.0f, 1.0f});
  return settings;
}

static std::vector<float> Floats(const InferenceTensor& tensor) {
  const std::span<const float> values = tensor.values<float>();
  return std::vector<float>(values.begin(), values.end());
}

static RgbImage Gray(int width, int height, const std::vector<std::uint8_t>& codes) {
  RgbImage image;
  image.set_width(width);
  image.set_height(height);
  std::vector<std::uint8_t>& pixels = image.pixels();
  for (const auto& code : codes) {
    pixels.insert(pixels.end(), {code, code, code});
  }
  return image;
}

TEST(ImageTensorCalculator, KeepsTheSizeAndWritesPlanarChannels) {
  RgbImage image;
  image.set_width(2);
  image.set_height(1);
  image.set_pixels({255, 0, 0, 0, 128, 255});
  const InferenceTensor tensor = ImageTensorCalculator::Run(image, Unnormalized(2, 1));
  EXPECT_EQ(tensor.shape(), (std::vector<std::int64_t>{1, 3, 1, 2}));
  const std::span<const float> values = tensor.values<float>();
  ASSERT_EQ(values.size(), 6u);
  const std::vector<float> expected = {1.0f, 0.0f, 0.0f, 128.0f / 255.0f, 0.0f, 1.0f};
  for (std::size_t index = 0; index < expected.size(); ++index) {
    EXPECT_NEAR(values[index], expected[index], ImageTensorCalculatorTest::kTolerance_) << index;
  }
}

TEST(ImageTensorCalculator, NormalizesWithTheImageNetStatisticsByDefault) {
  RgbImage image;
  image.set_width(1);
  image.set_height(1);
  image.set_pixels({255, 0, 128});
  ImageTensorSettings settings;
  settings.set_width(1);
  settings.set_height(1);
  const std::vector<float> values = Floats(ImageTensorCalculator::Run(image, settings));
  ASSERT_EQ(values.size(), 3u);
  EXPECT_NEAR(values[0], 2.2489083f, ImageTensorCalculatorTest::kTolerance_);
  EXPECT_NEAR(values[1], -2.0357143f, ImageTensorCalculatorTest::kTolerance_);
  EXPECT_NEAR(values[2], 0.4264924f, ImageTensorCalculatorTest::kTolerance_);
}

TEST(ImageTensorCalculator, AveragesTheCoveredAreaWhenShrinking) {
  const std::vector<float> square =
      Floats(ImageTensorCalculator::Run(Gray(2, 2, {0, 100, 200, 255}), Unnormalized(1, 1)));
  EXPECT_NEAR(square[0], 138.75f / 255.0f, ImageTensorCalculatorTest::kTolerance_);
  const std::vector<float> row =
      Floats(ImageTensorCalculator::Run(Gray(3, 1, {0, 90, 180}), Unnormalized(2, 1)));
  EXPECT_NEAR(row[0], 30.0f / 255.0f, ImageTensorCalculatorTest::kTolerance_);
  EXPECT_NEAR(row[1], 150.0f / 255.0f, ImageTensorCalculatorTest::kTolerance_);
}

TEST(ImageTensorCalculator, InterpolatesHalfPixelBilinearWhenEnlarging) {
  const std::vector<float> row =
      Floats(ImageTensorCalculator::Run(Gray(2, 1, {0, 200}), Unnormalized(4, 1)));
  ASSERT_EQ(row.size(), 12u);
  EXPECT_NEAR(row[0], 0.0f, ImageTensorCalculatorTest::kTolerance_);
  EXPECT_NEAR(row[1], 50.0f / 255.0f, ImageTensorCalculatorTest::kTolerance_);
  EXPECT_NEAR(row[2], 150.0f / 255.0f, ImageTensorCalculatorTest::kTolerance_);
  EXPECT_NEAR(row[3], 200.0f / 255.0f, ImageTensorCalculatorTest::kTolerance_);
}

TEST(ImageTensorCalculator, StretchesANonSquareFrameToTheTargetSize) {
  const InferenceTensor tensor =
      ImageTensorCalculator::Run(Gray(4, 2, {0, 0, 255, 255, 0, 0, 255, 255}), Unnormalized(2, 2));
  EXPECT_EQ(tensor.shape(), (std::vector<std::int64_t>{1, 3, 2, 2}));
  const std::span<const float> values = tensor.values<float>();
  EXPECT_NEAR(values[0], 0.0f, ImageTensorCalculatorTest::kTolerance_);
  EXPECT_NEAR(values[1], 1.0f, ImageTensorCalculatorTest::kTolerance_);
  EXPECT_NEAR(values[2], 0.0f, ImageTensorCalculatorTest::kTolerance_);
  EXPECT_NEAR(values[3], 1.0f, ImageTensorCalculatorTest::kTolerance_);
}

TEST(ImageTensorCalculator, RejectsInvalidInput) {
  EXPECT_THROW(ImageTensorCalculator::Run(RgbImage{}, Unnormalized(1, 1)), std::invalid_argument);
  EXPECT_THROW(ImageTensorCalculator::Run(Gray(1, 1, {0}), Unnormalized(0, 1)),
               std::invalid_argument);
  ImageTensorSettings zero_deviation = Unnormalized(1, 1);
  zero_deviation.standard_deviation()[1] = 0.0f;
  EXPECT_THROW(ImageTensorCalculator::Run(Gray(1, 1, {0}), zero_deviation), std::invalid_argument);
}

}  // namespace phase::infrastructure::onnx

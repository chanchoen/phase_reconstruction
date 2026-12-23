#include "core/io/label/rasterization_input_failure_text_converter.h"

#include <gtest/gtest.h>

namespace phase::core::io {

TEST(RasterizationInputFailureTextConverterTest, NamesEachRejectedInput) {
  EXPECT_EQ(RasterizationInputFailureTextConverter::Run(
                geometry::RasterizationInputFailure::kInconsistentGaussians),
            "Gaussian set has inconsistent field shapes.");
  EXPECT_EQ(RasterizationInputFailureTextConverter::Run(
                geometry::RasterizationInputFailure::kInvalidCamera),
            "Camera intrinsics are invalid.");
  EXPECT_EQ(RasterizationInputFailureTextConverter::Run(
                geometry::RasterizationInputFailure::kImageSizeMismatch),
            "Render image size must match the camera image size.");
  EXPECT_EQ(RasterizationInputFailureTextConverter::Run(
                geometry::RasterizationInputFailure::kSettingsOutOfRange),
            "Render settings are out of range.");
}

}  // namespace phase::core::io

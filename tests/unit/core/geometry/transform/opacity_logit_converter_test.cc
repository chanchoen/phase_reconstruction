#include "core/geometry/transform/opacity_logit_converter.h"

#include <gtest/gtest.h>

namespace phase::core::geometry {

TEST(OpacityLogitConverterTest, ZeroLogitIsHalfOpacity) {
  EXPECT_FLOAT_EQ(OpacityLogitConverter::ToOpacity(0.0f), 0.5f);
  EXPECT_DOUBLE_EQ(OpacityLogitConverter::ToOpacity(0.0), 0.5);
}

TEST(OpacityLogitConverterTest, LogitInvertsOpacity) {
  for (const float opacity : {0.01f, 0.25f, 0.5f, 0.9f}) {
    EXPECT_NEAR(OpacityLogitConverter::ToOpacity(OpacityLogitConverter::ToLogit(opacity)), opacity,
                1e-6f);
  }
  EXPECT_NEAR(OpacityLogitConverter::ToOpacity(OpacityLogitConverter::ToLogit(0.3)), 0.3, 1e-12);
}

}  // namespace phase::core::geometry

#include "infrastructure/sfm/vulkan/float_state_converter.h"

#include <gtest/gtest.h>

#include <vector>

namespace phase::infrastructure::sfm {

TEST(FloatStateConverterTest, WritesTheAxesOfEachVectorInOrder) {
  const std::vector<float> values =
      FloatStateConverter::Run({Eigen::Vector3d(1.0, 2.0, 3.0), Eigen::Vector3d(-4.0, 0.5, 6.0)});
  EXPECT_EQ(values, (std::vector<float>{1.0f, 2.0f, 3.0f, -4.0f, 0.5f, 6.0f}));
}

TEST(FloatStateConverterTest, WritesNothingForNoVectors) {
  EXPECT_TRUE(FloatStateConverter::Run({}).empty());
}

}  // namespace phase::infrastructure::sfm

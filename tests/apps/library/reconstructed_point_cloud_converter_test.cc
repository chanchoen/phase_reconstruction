#include "apps/library/reconstructed_point_cloud_converter.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace phase::apps::library {

TEST(ReconstructedPointCloudConverterTest, WritesThePositionAndColorOfEachPointTogether) {
  domain::geometry::PointCloud point_cloud;
  point_cloud.positions().resize(2, 3);
  point_cloud.positions() << 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f;
  point_cloud.colors().resize(2, 3);
  point_cloud.colors() << 10, 20, 30, 40, 50, 60;

  const std::shared_ptr<const ReconstructedPointCloud> converted =
      ReconstructedPointCloudConverter::Run(point_cloud);
  ASSERT_NE(converted, nullptr);
  EXPECT_EQ(converted->positions(), (std::vector<float>{1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f}));
  EXPECT_EQ(converted->colors(), (std::vector<std::uint8_t>{10, 20, 30, 40, 50, 60}));
}

}  // namespace phase::apps::library

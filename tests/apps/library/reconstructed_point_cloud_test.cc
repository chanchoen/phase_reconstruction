#include "phase/reconstructed_point_cloud.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace phase {

TEST(ReconstructedPointCloudTest, KeepsThePositionsAndColorsOfItsPoints) {
  const ReconstructedPointCloud point_cloud(std::vector<float>{1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f},
                                            std::vector<std::uint8_t>{10, 20, 30, 40, 50, 60});
  EXPECT_EQ(point_cloud.positions(), (std::vector<float>{1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f}));
  EXPECT_EQ(point_cloud.colors(), (std::vector<std::uint8_t>{10, 20, 30, 40, 50, 60}));
}

TEST(ReconstructedPointCloudTest, RejectsValuesThatDoNotFormPoints) {
  EXPECT_THROW(
      ReconstructedPointCloud(std::vector<float>{1.0f, 2.0f}, std::vector<std::uint8_t>{10, 20}),
      std::invalid_argument);
  EXPECT_THROW(
      ReconstructedPointCloud(std::vector<float>{1.0f, 2.0f, 3.0f}, std::vector<std::uint8_t>()),
      std::invalid_argument);
}

}  // namespace phase

#include "core/geometry/subset_selection/observed_point_row_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace phase::core::geometry {

static domain::frame::SparseModel ModelWithTwoImagesAndThreeTracks() {
  domain::frame::SparseModel model;
  for (const std::uint32_t image_id : {7u, 9u}) {
    domain::frame::SparseImage image;
    image.set_image_id(image_id);
    image.set_name("image_" + std::to_string(image_id) + ".jpg");
    model.images().push_back(image);
  }
  model.point_positions() = Eigen::MatrixXf::Zero(3, 3);
  model.point_colors() = Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>::Zero(3, 3);
  model.point_errors() = Eigen::VectorXf::Zero(3);
  model.point_track_lengths() = Eigen::Vector3i(2, 1, 3);
  model.point_track_image_ids() = {7, 9, 9, 7, 7, 9};
  return model;
}

TEST(ObservedPointRowCalculatorTest, ListsThePointsEachViewObserved) {
  const domain::frame::SparseModel model = ModelWithTwoImagesAndThreeTracks();
  const std::vector<std::vector<Eigen::Index>> rows =
      ObservedPointRowCalculator::Run(model, {"image_9.jpg", "image_7.jpg", "other.jpg"});
  ASSERT_EQ(rows.size(), 3u);
  EXPECT_EQ(rows[0], (std::vector<Eigen::Index>{0, 1, 2}));
  EXPECT_EQ(rows[1], (std::vector<Eigen::Index>{0, 2}));
  EXPECT_TRUE(rows[2].empty());
}

TEST(ObservedPointRowCalculatorTest, AModelWithoutTracksListsNothing) {
  domain::frame::SparseModel model = ModelWithTwoImagesAndThreeTracks();
  model.point_track_image_ids().clear();
  EXPECT_TRUE(ObservedPointRowCalculator::Run(model, {"image_7.jpg"}).empty());
}

TEST(ObservedPointRowCalculatorTest, TracksThatDisagreeWithTheirLengthsListNothing) {
  domain::frame::SparseModel model = ModelWithTwoImagesAndThreeTracks();
  model.point_track_image_ids().pop_back();
  EXPECT_TRUE(ObservedPointRowCalculator::Run(model, {"image_7.jpg"}).empty());
}

}  // namespace phase::core::geometry

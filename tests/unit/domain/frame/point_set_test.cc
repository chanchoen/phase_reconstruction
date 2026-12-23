#include "domain/frame/point_set.h"

#include <memory>
#include <stdexcept>

#include <gtest/gtest.h>

namespace phase::domain::frame {

static std::shared_ptr<const geometry::PointCloud> MakeCloud(Eigen::Index count) {
  std::shared_ptr<geometry::PointCloud> cloud = std::make_shared<geometry::PointCloud>();
  cloud->positions() = Eigen::MatrixXf::Zero(count, 3);
  return cloud;
}

static std::shared_ptr<const geometry::PointViews> MakeViews(const Eigen::VectorXi& views) {
  std::shared_ptr<geometry::PointViews> point_views = std::make_shared<geometry::PointViews>();
  point_views->SetSingleViews(views);
  return point_views;
}

static std::shared_ptr<const CaptureSet> MakeCapture(std::size_t view_count) {
  std::shared_ptr<CaptureSet> capture_set = std::make_shared<CaptureSet>();
  capture_set->set_views(std::vector<OptimizationView>(view_count));
  return capture_set;
}

TEST(PointSetTest, StartsEmptyWithEveryPart) {
  const PointSet points;
  EXPECT_EQ(points.size(), 0);
  EXPECT_TRUE(points.IsValid());
  ASSERT_NE(points.point_cloud(), nullptr);
  ASSERT_NE(points.point_views(), nullptr);
  ASSERT_NE(points.capture_set(), nullptr);
}

TEST(PointSetTest, KeepsThePartsItIsGiven) {
  const std::shared_ptr<const CaptureSet> capture_set = MakeCapture(2);
  const PointSet points(MakeCloud(2), MakeViews(Eigen::Vector2i(1, 0)), capture_set);
  EXPECT_EQ(points.size(), 2);
  EXPECT_TRUE(points.IsValid());
  EXPECT_EQ(points.capture_set(), capture_set) << "the capture set is shared, not copied";
}

TEST(PointSetTest, RefusesPartsThatDisagree) {
  EXPECT_THROW(PointSet(nullptr, MakeViews(Eigen::Vector2i(0, 0)), MakeCapture(1)),
               std::invalid_argument);
  EXPECT_THROW(PointSet(MakeCloud(3), MakeViews(Eigen::Vector2i(0, 0)), MakeCapture(1)),
               std::invalid_argument)
      << "fewer point views than points";
  EXPECT_THROW(PointSet(MakeCloud(2), MakeViews(Eigen::Vector2i(0, 2)), MakeCapture(2)),
               std::invalid_argument)
      << "a view past the capture set";
}

TEST(PointSetTest, LetsTracksNameSkippedImages) {
  std::shared_ptr<CaptureSet> capture_set = std::make_shared<CaptureSet>();
  capture_set->set_views(std::vector<OptimizationView>(1));
  capture_set->skipped_images().resize(1);
  EXPECT_NO_THROW(PointSet(MakeCloud(1), MakeViews(Eigen::VectorXi::Constant(1, 1)), capture_set));
}

TEST(PointSetTest, IsAGeometryObject) {
  const std::shared_ptr<const geometry::GeometryObject> object = std::make_shared<PointSet>();
  EXPECT_EQ(object->size(), 0);
}

}  // namespace phase::domain::frame

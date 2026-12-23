#include "core/module/reconstruction/depth_estimation/depth_surface_point_set_converter.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"
#include "domain/geometry/point_cloud.h"
#include "domain/geometry/point_views.h"

namespace phase::core::module {

static DepthSurfacePoints MakeTwoViewPoints() {
  std::shared_ptr<domain::geometry::PointCloud> cloud =
      std::make_shared<domain::geometry::PointCloud>();
  cloud->positions() = Eigen::MatrixXf::Zero(2, 3);
  std::shared_ptr<domain::geometry::PointViews> point_views =
      std::make_shared<domain::geometry::PointViews>();
  point_views->SetSingleViews(Eigen::Vector2i(0, 1));
  point_views->set_spacing(0.01f);
  return DepthSurfacePoints(std::move(cloud), std::move(point_views),
                            std::vector<domain::frame::PinholeCamera>(2), 2);
}

TEST(DepthSurfacePointSetConverterTest, KeepsThePointsWithTheirViewsCamerasAndImageNames) {
  const DepthSurfacePoints points = MakeTwoViewPoints();
  ASSERT_EQ(points.point_cloud()->size(), 2);
  const std::vector<std::string> names = {"0.jpg", "1.jpg"};
  const std::shared_ptr<const domain::frame::PointSet> set =
      DepthSurfacePointSetConverter::Run(points, names);
  EXPECT_EQ(set->point_cloud(), points.point_cloud());
  EXPECT_EQ(set->point_views(), points.point_views());
  EXPECT_EQ(set->capture_set()->Cameras().size(), points.cameras().size());
  EXPECT_EQ(set->capture_set()->image_names(), names);
  EXPECT_TRUE(set->IsValid());
}

TEST(DepthSurfacePointSetConverterTest, LeavesTheViewsUnnamedWhenTheNamesDoNotFitTheCameras) {
  const DepthSurfacePoints points = MakeTwoViewPoints();
  const std::shared_ptr<const domain::frame::PointSet> set =
      DepthSurfacePointSetConverter::Run(points, {"0.jpg"});
  EXPECT_TRUE(set->capture_set()->image_names().empty());
  EXPECT_TRUE(set->IsValid());
}

}  // namespace phase::core::module

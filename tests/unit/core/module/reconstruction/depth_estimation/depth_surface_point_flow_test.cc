#include "core/module/reconstruction/depth_estimation/depth_surface_point_flow.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <stop_token>
#include <vector>

#include "core/ports/common/null_progress_reporter.h"
#include "test_support/depth_wall_scene.h"
#include "test_support/fixed_depth_estimator.h"
#include "test_support/recording_progress_reporter.h"

namespace phase::core::module {

using ::phase::test_support::DepthWallScene;
using ::phase::test_support::FixedDepthEstimator;
using ::phase::test_support::MakeDepthWallPoints;
using ::phase::test_support::MakeDepthWallViews;

struct DepthSurfacePointFlowScene {
  static constexpr std::size_t kViewCount_ = 6;
  static constexpr float kEstimatedDepth_ = 0.5f;
};

static std::optional<DepthSurfacePoints> RunFlowWithViewPointRows(
    const DepthSurfacePointOptions& options,
    const std::vector<domain::frame::OptimizationView>& views, const Eigen::MatrixXf& sfm_points,
    const std::vector<std::vector<Eigen::Index>>& view_point_rows, FixedDepthEstimator* estimator) {
  cache::ViewImageCache image_cache;
  return DepthSurfacePointFlow::Run(options, views, sfm_points, view_point_rows, *estimator,
                                    image_cache, std::make_shared<ports::NullProgressReporter>(),
                                    std::stop_token());
}

static std::optional<DepthSurfacePoints> RunFlow(
    const DepthSurfacePointOptions& options,
    const std::vector<domain::frame::OptimizationView>& views, const Eigen::MatrixXf& sfm_points,
    FixedDepthEstimator* estimator) {
  return RunFlowWithViewPointRows(options, views, sfm_points, {}, estimator);
}

TEST(DepthSurfacePointFlowTest, LiftsAPointCloudOnTheSurfaceAtTheScaleOfTheSparsePoints) {
  FixedDepthEstimator estimator(DepthWallScene::kWidth_ / 2, DepthWallScene::kHeight_ / 2,
                                DepthSurfacePointFlowScene::kEstimatedDepth_);
  const std::optional<DepthSurfacePoints> points = RunFlow(
      DepthSurfacePointOptions(), MakeDepthWallViews(DepthSurfacePointFlowScene::kViewCount_),
      MakeDepthWallPoints(), &estimator);
  ASSERT_TRUE(points.has_value());
  EXPECT_EQ(points->fitted_view_count(), DepthSurfacePointFlowScene::kViewCount_);
  const domain::geometry::PointCloud& cloud = *points->point_cloud();
  const domain::geometry::PointViews& point_views = *points->point_views();
  ASSERT_GT(cloud.size(), 0);
  EXPECT_TRUE(cloud.IsValid());
  EXPECT_TRUE(cloud.has_colors());
  EXPECT_TRUE(cloud.has_normals());
  EXPECT_TRUE(point_views.IsValidFor(cloud.size()));
  EXPECT_EQ(point_views.track_lengths(), Eigen::VectorXi::Ones(cloud.size()));
  EXPECT_LT(point_views.track_views().maxCoeff(),
            static_cast<int>(DepthSurfacePointFlowScene::kViewCount_));
  EXPECT_FLOAT_EQ(point_views.spacing(), DepthSurfacePointOptions::kDefaultPointSpacing_);
  ASSERT_EQ(points->cameras().size(), DepthSurfacePointFlowScene::kViewCount_);
  EXPECT_EQ(points->cameras().front().width(), DepthWallScene::kWidth_ / 2)
      << "the cameras of the depth maps the points come from";
  for (Eigen::Index row = 0; row < cloud.size(); ++row) {
    EXPECT_NEAR(cloud.positions()(row, 2), DepthWallScene::kWallDepth_, 0.02f);
    EXPECT_EQ(cloud.colors()(row, 0), DepthWallScene::kRed_);
    EXPECT_EQ(cloud.colors()(row, 1), DepthWallScene::kGreen_);
    EXPECT_EQ(cloud.colors()(row, 2), DepthWallScene::kBlue_);
  }
}

TEST(DepthSurfacePointFlowTest, LiftsNothingWithoutASpacing) {
  FixedDepthEstimator estimator(DepthWallScene::kWidth_ / 2, DepthWallScene::kHeight_ / 2,
                                DepthSurfacePointFlowScene::kEstimatedDepth_);
  DepthSurfacePointOptions options;
  options.set_point_spacing(0.0f);
  const std::optional<DepthSurfacePoints> points =
      RunFlow(options, MakeDepthWallViews(DepthSurfacePointFlowScene::kViewCount_),
              MakeDepthWallPoints(), &estimator);
  ASSERT_TRUE(points.has_value());
  EXPECT_EQ(points->point_cloud()->size(), 0);
  EXPECT_TRUE(estimator.call_sizes().empty());
}

TEST(DepthSurfacePointFlowTest, FitsNoViewWithoutEnoughSparsePoints) {
  FixedDepthEstimator estimator(DepthWallScene::kWidth_, DepthWallScene::kHeight_,
                                DepthSurfacePointFlowScene::kEstimatedDepth_);
  const Eigen::MatrixXf few_points = MakeDepthWallPoints().topRows(8);
  const std::optional<DepthSurfacePoints> points =
      RunFlow(DepthSurfacePointOptions(),
              MakeDepthWallViews(DepthSurfacePointFlowScene::kViewCount_), few_points, &estimator);
  ASSERT_TRUE(points.has_value());
  EXPECT_EQ(points->fitted_view_count(), 0u);
  EXPECT_EQ(points->point_cloud()->size(), 0);
}

TEST(DepthSurfacePointFlowTest, FitsEachViewToTheSparsePointsItObserved) {
  FixedDepthEstimator estimator(DepthWallScene::kWidth_ / 2, DepthWallScene::kHeight_ / 2,
                                DepthSurfacePointFlowScene::kEstimatedDepth_);
  const Eigen::MatrixXf sfm_points = MakeDepthWallPoints();
  std::vector<Eigen::Index> all_rows(static_cast<std::size_t>(sfm_points.rows()));
  for (std::size_t row = 0; row < all_rows.size(); ++row) {
    all_rows[row] = static_cast<Eigen::Index>(row);
  }
  std::vector<std::vector<Eigen::Index>> view_point_rows(DepthSurfacePointFlowScene::kViewCount_,
                                                         all_rows);
  view_point_rows[0].clear();
  const std::optional<DepthSurfacePoints> points = RunFlowWithViewPointRows(
      DepthSurfacePointOptions(), MakeDepthWallViews(DepthSurfacePointFlowScene::kViewCount_),
      sfm_points, view_point_rows, &estimator);
  ASSERT_TRUE(points.has_value());
  EXPECT_EQ(points->fitted_view_count(), DepthSurfacePointFlowScene::kViewCount_ - 1)
      << "a view that observed no sparse point";
  EXPECT_GT(points->point_cloud()->size(), 0);
  EXPECT_EQ((points->point_views()->FirstViews().array() == 0).count(), 0)
      << "no point comes from the unfitted view";
}

TEST(DepthSurfacePointFlowTest, EstimatesInRunsAndSkipsViewsWithoutAnImage) {
  FixedDepthEstimator estimator(DepthWallScene::kWidth_, DepthWallScene::kHeight_,
                                DepthSurfacePointFlowScene::kEstimatedDepth_);
  std::vector<domain::frame::OptimizationView> views = MakeDepthWallViews(11);
  views[9].image().set_codes(nullptr);
  const std::optional<DepthSurfacePoints> points =
      RunFlow(DepthSurfacePointOptions(), views, MakeDepthWallPoints(), &estimator);
  ASSERT_TRUE(points.has_value());
  EXPECT_EQ(estimator.call_sizes(), (std::vector<std::size_t>{4, 4, 2}));
  EXPECT_EQ(points->fitted_view_count(), 10u) << "the view without an image is not fitted";
  EXPECT_EQ((points->point_views()->FirstViews().array() == 9).count(), 0);
  EXPECT_GT((points->point_views()->FirstViews().array() == 10).count(), 0);
}

TEST(DepthSurfacePointFlowTest, StopsWhenAskedAndReportsProgressToTheEnd) {
  FixedDepthEstimator estimator(DepthWallScene::kWidth_, DepthWallScene::kHeight_,
                                DepthSurfacePointFlowScene::kEstimatedDepth_);
  const std::vector<domain::frame::OptimizationView> views =
      MakeDepthWallViews(DepthSurfacePointFlowScene::kViewCount_);
  const Eigen::MatrixXf sfm_points = MakeDepthWallPoints();
  cache::ViewImageCache image_cache;
  std::stop_source stop;
  stop.request_stop();
  EXPECT_FALSE(DepthSurfacePointFlow::Run(
                   DepthSurfacePointOptions(), views, sfm_points, {}, estimator, image_cache,
                   std::make_shared<ports::NullProgressReporter>(), stop.get_token())
                   .has_value());
  EXPECT_TRUE(estimator.call_sizes().empty());
  const std::shared_ptr<test_support::RecordingProgressReporter> progress =
      std::make_shared<test_support::RecordingProgressReporter>();
  ASSERT_TRUE(DepthSurfacePointFlow::Run(DepthSurfacePointOptions(), views, sfm_points, {},
                                         estimator, image_cache, progress, std::stop_token())
                  .has_value());
  const std::vector<float> fractions = progress->fractions();
  ASSERT_FALSE(fractions.empty());
  EXPECT_FLOAT_EQ(fractions.front(), 0.0f);
  EXPECT_FLOAT_EQ(fractions.back(), 1.0f);
  for (std::size_t report_index = 1; report_index < fractions.size(); ++report_index) {
    EXPECT_GE(fractions[report_index], fractions[report_index - 1]);
  }
}

TEST(DepthSurfacePointsTest, KeepsAPointCloudWhoseViewsMatchItsRows) {
  std::shared_ptr<domain::geometry::PointCloud> cloud =
      std::make_shared<domain::geometry::PointCloud>();
  cloud->positions() = Eigen::MatrixXf::Zero(2, 3);
  std::shared_ptr<domain::geometry::PointViews> point_views =
      std::make_shared<domain::geometry::PointViews>();
  point_views->SetSingleViews(Eigen::VectorXi::Zero(2));
  point_views->set_spacing(0.02f);

  const DepthSurfacePoints points(cloud, point_views, {domain::frame::PinholeCamera()}, 3);

  EXPECT_EQ(points.point_cloud()->size(), 2);
  EXPECT_EQ(points.fitted_view_count(), 3u);
}

TEST(DepthSurfacePointsTest, StaysEmptyWhenTheViewsDoNotMatchThePointCloud) {
  std::shared_ptr<domain::geometry::PointCloud> cloud =
      std::make_shared<domain::geometry::PointCloud>();
  cloud->positions() = Eigen::MatrixXf::Zero(2, 3);
  std::shared_ptr<domain::geometry::PointViews> point_views =
      std::make_shared<domain::geometry::PointViews>();
  point_views->SetSingleViews(Eigen::VectorXi::Zero(1));
  point_views->set_spacing(0.02f);

  const DepthSurfacePoints points(cloud, point_views, {domain::frame::PinholeCamera()}, 3);

  EXPECT_EQ(points.point_cloud()->size(), 0);
  EXPECT_EQ(points.point_views()->size(), 0);
  EXPECT_TRUE(points.cameras().empty());
  EXPECT_EQ(points.fitted_view_count(), 0u);
}

}  // namespace phase::core::module

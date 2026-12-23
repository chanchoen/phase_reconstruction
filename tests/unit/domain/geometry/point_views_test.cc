#include "domain/geometry/point_views.h"

#include <gtest/gtest.h>

namespace phase::domain::geometry {

static PointViews MakeTracks() {
  PointViews views;
  views.point_ids() = {7, 9};
  views.errors() = Eigen::Vector2f(0.5f, 1.5f);
  views.track_lengths() = Eigen::Vector2i(2, 1);
  views.track_views() = Eigen::Vector3i(0, 2, 1);
  return views;
}

TEST(PointViewsTest, StartsEmptyAndFitsNoPoints) {
  const PointViews views;
  EXPECT_EQ(views.size(), 0);
  EXPECT_TRUE(views.IsValidFor(0));
  EXPECT_TRUE(views.IsValidFor(3)) << "points need not know their views";
  EXPECT_FALSE(views.HasTracks());
}

TEST(PointViewsTest, KeepsWholeTracks) {
  const PointViews views = MakeTracks();
  EXPECT_EQ(views.size(), 2);
  EXPECT_TRUE(views.IsValid());
  EXPECT_TRUE(views.HasTracks());
  EXPECT_EQ(views.FirstViews(), Eigen::Vector2i(0, 1));
}

TEST(PointViewsTest, NeedsEveryPerPointListToMatchThePoints) {
  PointViews views = MakeTracks();
  EXPECT_FALSE(views.IsValidFor(3));
  views.track_views() = Eigen::Vector2i(0, 2);
  EXPECT_FALSE(views.IsValid()) << "fewer track views than the lengths add up to";
  views = MakeTracks();
  views.track_views()(1) = -2;
  EXPECT_FALSE(views.IsValid()) << "view below the unknown view";
  views = MakeTracks();
  views.point_ids().pop_back();
  EXPECT_FALSE(views.IsValid());
  views = MakeTracks();
  views.set_spacing(-1.0f);
  EXPECT_FALSE(views.IsValid());
}

TEST(PointViewsTest, KeepsTrackLengthsWithoutTheirViews) {
  PointViews views = MakeTracks();
  views.track_views().resize(0);
  EXPECT_TRUE(views.IsValid());
  EXPECT_FALSE(views.HasTracks());
  EXPECT_EQ(views.FirstViews(), Eigen::Vector2i::Constant(PointViews::kUnknownView_));
}

TEST(PointViewsTest, GivesDepthPointsOneViewEach) {
  PointViews views;
  views.SetSingleViews(Eigen::Vector3i(4, PointViews::kUnknownView_, 0));
  views.set_spacing(0.02f);
  EXPECT_EQ(views.size(), 3);
  EXPECT_TRUE(views.IsValid());
  EXPECT_EQ(views.track_lengths(), Eigen::Vector3i::Ones());
  EXPECT_EQ(views.FirstViews(), Eigen::Vector3i(4, PointViews::kUnknownView_, 0));
}

}  // namespace phase::domain::geometry

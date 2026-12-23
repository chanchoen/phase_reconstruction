#include "domain/frame/camera_trajectory.h"

#include <gtest/gtest.h>

#include <limits>
#include <optional>
#include <vector>

namespace phase::domain::frame {

static TrajectorySample SampleAt(double time_s) {
  TrajectorySample sample;
  sample.set_time_s(time_s);
  return sample;
}

static TrajectoryIntrinsics MakeIntrinsics(double fx, double fy, double cx, double cy) {
  TrajectoryIntrinsics intrinsics;
  intrinsics.set_fx(fx);
  intrinsics.set_fy(fy);
  intrinsics.set_cx(cx);
  intrinsics.set_cy(cy);
  return intrinsics;
}

TEST(TrajectoryIntrinsicsTest, StartsAtZeroAndIsNotValid) {
  const TrajectoryIntrinsics intrinsics;
  EXPECT_DOUBLE_EQ(intrinsics.fx(), 0.0);
  EXPECT_DOUBLE_EQ(intrinsics.fy(), 0.0);
  EXPECT_DOUBLE_EQ(intrinsics.cx(), 0.0);
  EXPECT_DOUBLE_EQ(intrinsics.cy(), 0.0);
  EXPECT_FALSE(intrinsics.IsValid());
}

TEST(TrajectoryIntrinsicsTest, KeepsTheFieldsItIsGiven) {
  const TrajectoryIntrinsics intrinsics = MakeIntrinsics(100.0, 101.0, 32.0, 24.0);
  EXPECT_DOUBLE_EQ(intrinsics.fx(), 100.0);
  EXPECT_DOUBLE_EQ(intrinsics.fy(), 101.0);
  EXPECT_DOUBLE_EQ(intrinsics.cx(), 32.0);
  EXPECT_DOUBLE_EQ(intrinsics.cy(), 24.0);
  EXPECT_TRUE(intrinsics.IsValid());
}

TEST(TrajectorySampleTest, StartsUnnamedAtTimeZeroWithAnIdentityPose) {
  const TrajectorySample sample;
  EXPECT_TRUE(sample.name().empty());
  EXPECT_DOUBLE_EQ(sample.time_s(), 0.0);
  EXPECT_TRUE(sample.pose().IsValid());
  EXPECT_TRUE(sample.world_from_camera().isIdentity());
  EXPECT_FALSE(sample.intrinsics().has_value());
}

TEST(TrajectorySampleTest, KeepsTheFieldsItIsGiven) {
  geometry::RigidTransform pose;
  pose.translation() = Eigen::Vector3f(1.0f, 2.0f, 3.0f);
  Eigen::Matrix4d world_from_camera = Eigen::Matrix4d::Identity();
  world_from_camera(0, 3) = 4.0;
  TrajectorySample sample;
  sample.set_name("frame_0001");
  sample.set_time_s(0.5);
  sample.set_pose(pose);
  sample.set_world_from_camera(world_from_camera);
  sample.set_intrinsics(MakeIntrinsics(10.0, 11.0, 5.0, 4.0));
  EXPECT_EQ(sample.name(), "frame_0001");
  EXPECT_DOUBLE_EQ(sample.time_s(), 0.5);
  EXPECT_EQ(sample.pose().translation(), Eigen::Vector3f(1.0f, 2.0f, 3.0f));
  EXPECT_EQ(sample.world_from_camera(), world_from_camera);
  ASSERT_TRUE(sample.intrinsics().has_value());
  EXPECT_DOUBLE_EQ(sample.intrinsics()->fy(), 11.0);
}

TEST(CameraTrajectoryTest, StartsEmptyInOpenCvAxesWithZUp) {
  const CameraTrajectory trajectory;
  EXPECT_TRUE(trajectory.samples().empty());
  EXPECT_EQ(trajectory.axes(), TrajectoryAxes::kOpenCv);
  EXPECT_EQ(trajectory.world_up(), TrajectoryWorldUp::kZUp);
  EXPECT_EQ(trajectory.format(), TrajectoryFormat::kUnknown);
  EXPECT_EQ(trajectory.pose_source(), TrajectoryPoseSource::kUnknown);
  EXPECT_FALSE(trajectory.is_scale_measured());
  EXPECT_TRUE(trajectory.IsValid());
}

TEST(CameraTrajectoryTest, KeepsTheFieldsItIsGiven) {
  CameraTrajectory trajectory;
  trajectory.set_samples({SampleAt(0.0), SampleAt(0.1)});
  trajectory.set_axes(TrajectoryAxes::kOpenGl);
  trajectory.set_world_up(TrajectoryWorldUp::kYUp);
  trajectory.set_format(TrajectoryFormat::kTum);
  trajectory.set_pose_source(TrajectoryPoseSource::kTum);
  trajectory.set_is_scale_measured(true);
  EXPECT_EQ(trajectory.samples().size(), 2u);
  EXPECT_EQ(trajectory.axes(), TrajectoryAxes::kOpenGl);
  EXPECT_EQ(trajectory.world_up(), TrajectoryWorldUp::kYUp);
  EXPECT_EQ(trajectory.format(), TrajectoryFormat::kTum);
  EXPECT_EQ(trajectory.pose_source(), TrajectoryPoseSource::kTum);
  EXPECT_TRUE(trajectory.is_scale_measured());
}

TEST(CameraTrajectoryTest, AcceptsStrictlyIncreasingTimes) {
  CameraTrajectory trajectory;
  trajectory.set_samples({SampleAt(0.0), SampleAt(0.1), SampleAt(0.25)});
  EXPECT_TRUE(trajectory.IsValid());
}

TEST(CameraTrajectoryTest, RejectsRepeatedOrDecreasingTimes) {
  CameraTrajectory trajectory;
  trajectory.set_samples({SampleAt(0.0), SampleAt(0.0)});
  EXPECT_FALSE(trajectory.IsValid());
  trajectory.set_samples({SampleAt(0.2), SampleAt(0.1)});
  EXPECT_FALSE(trajectory.IsValid());
}

TEST(CameraTrajectoryTest, RejectsNonFiniteTimesAndInvalidPoses) {
  CameraTrajectory trajectory;
  trajectory.set_samples({SampleAt(std::numeric_limits<double>::quiet_NaN())});
  EXPECT_FALSE(trajectory.IsValid());
  trajectory.set_samples({SampleAt(0.0)});
  trajectory.samples()[0].pose().rotation() = Eigen::Vector4f(2.0f, 0.0f, 0.0f, 0.0f);
  EXPECT_FALSE(trajectory.IsValid());
  trajectory.set_samples({SampleAt(0.0)});
  trajectory.samples()[0].world_from_camera()(0, 3) = std::numeric_limits<double>::infinity();
  EXPECT_FALSE(trajectory.IsValid());
}

TEST(CameraTrajectoryTest, IntrinsicsNeedPositiveFiniteFocalLengths) {
  CameraTrajectory trajectory;
  trajectory.set_samples({SampleAt(0.0)});
  trajectory.samples()[0].set_intrinsics(MakeIntrinsics(100.0, 101.0, 32.0, 24.0));
  EXPECT_TRUE(trajectory.IsValid());
  trajectory.samples()[0].intrinsics()->set_fy(0.0);
  EXPECT_FALSE(trajectory.IsValid());
  trajectory.samples()[0].set_intrinsics(
      MakeIntrinsics(100.0, 100.0, std::numeric_limits<double>::quiet_NaN(), 24.0));
  EXPECT_FALSE(trajectory.IsValid());
}

}  // namespace phase::domain::frame

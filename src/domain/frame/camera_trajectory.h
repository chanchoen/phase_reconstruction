#ifndef DOMAIN_FRAME_CAMERA_TRAJECTORY_H_
#define DOMAIN_FRAME_CAMERA_TRAJECTORY_H_

#include <optional>
#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/geometry/rigid_transform.h"

namespace phase::domain::frame {

enum class TrajectoryAxes { kOpenCv, kOpenGl };
enum class TrajectoryWorldUp { kZUp, kYUp };
enum class TrajectoryFormat { kUnknown, kArkitJson, kTum };
enum class TrajectoryPoseSource { kUnknown, kArkitAlignedPose, kArkitPose, kTum };

class TrajectoryIntrinsics {
 public:
  bool IsValid() const;

  double fx() const;
  void set_fx(double fx);
  double fy() const;
  void set_fy(double fy);
  double cx() const;
  void set_cx(double cx);
  double cy() const;
  void set_cy(double cy);

 private:
  double fx_ = 0.0;
  double fy_ = 0.0;
  double cx_ = 0.0;
  double cy_ = 0.0;
};

class TrajectorySample {
 public:
  const std::string& name() const;
  void set_name(const std::string& name);
  double time_s() const;
  void set_time_s(double time_s);
  const geometry::RigidTransform& pose() const;
  geometry::RigidTransform& pose();
  void set_pose(const geometry::RigidTransform& pose);
  const Eigen::Matrix4d& world_from_camera() const;
  Eigen::Matrix4d& world_from_camera();
  void set_world_from_camera(const Eigen::Matrix4d& world_from_camera);
  const std::optional<TrajectoryIntrinsics>& intrinsics() const;
  std::optional<TrajectoryIntrinsics>& intrinsics();
  void set_intrinsics(const std::optional<TrajectoryIntrinsics>& intrinsics);

 private:
  std::string name_;
  double time_s_ = 0.0;
  geometry::RigidTransform pose_;
  Eigen::Matrix4d world_from_camera_ = Eigen::Matrix4d::Identity();
  std::optional<TrajectoryIntrinsics> intrinsics_;
};

class CameraTrajectory {
 public:
  bool IsValid() const;

  const std::vector<TrajectorySample>& samples() const;
  std::vector<TrajectorySample>& samples();
  void set_samples(const std::vector<TrajectorySample>& samples);
  TrajectoryAxes axes() const;
  void set_axes(TrajectoryAxes axes);
  TrajectoryWorldUp world_up() const;
  void set_world_up(TrajectoryWorldUp world_up);
  TrajectoryFormat format() const;
  void set_format(TrajectoryFormat format);
  TrajectoryPoseSource pose_source() const;
  void set_pose_source(TrajectoryPoseSource pose_source);
  bool is_scale_measured() const;
  void set_is_scale_measured(bool is_scale_measured);

 private:
  std::vector<TrajectorySample> samples_;
  TrajectoryAxes axes_ = TrajectoryAxes::kOpenCv;
  TrajectoryWorldUp world_up_ = TrajectoryWorldUp::kZUp;
  TrajectoryFormat format_ = TrajectoryFormat::kUnknown;
  TrajectoryPoseSource pose_source_ = TrajectoryPoseSource::kUnknown;
  bool is_scale_measured_ = false;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_CAMERA_TRAJECTORY_H_

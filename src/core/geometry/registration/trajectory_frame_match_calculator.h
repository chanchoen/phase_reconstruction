#ifndef CORE_GEOMETRY_REGISTRATION_TRAJECTORY_FRAME_MATCH_CALCULATOR_H_
#define CORE_GEOMETRY_REGISTRATION_TRAJECTORY_FRAME_MATCH_CALCULATOR_H_

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/camera_trajectory.h"

namespace phase::core::geometry {

class TrajectoryFrame {
 public:
  const std::string& name() const;
  void set_name(const std::string& name);
  const std::optional<double>& timestamp() const;
  void set_timestamp(const std::optional<double>& timestamp);

 private:
  std::string name_;
  std::optional<double> timestamp_;
};

class TrajectoryFrameMatchOptions {
 public:
  double time_tolerance() const;
  void set_time_tolerance(double time_tolerance);
  double time_offset() const;
  void set_time_offset(double time_offset);

 private:
  double time_tolerance_ = 0.02;
  double time_offset_ = 0.0;
};

enum class TrajectoryMatchKind { kName, kExactTime, kInterpolated, kNearest };
enum class TrajectoryMatchSkipReason {
  kNoSample,
  kOutOfTolerance,
};

class TrajectoryFrameMatch {
 public:
  std::size_t frame_index() const;
  void set_frame_index(std::size_t frame_index);
  TrajectoryMatchKind kind() const;
  void set_kind(TrajectoryMatchKind kind);
  const Eigen::Matrix4d& world_from_camera() const;
  Eigen::Matrix4d& world_from_camera();
  void set_world_from_camera(const Eigen::Matrix4d& world_from_camera);
  const std::optional<domain::frame::TrajectoryIntrinsics>& intrinsics() const;
  std::optional<domain::frame::TrajectoryIntrinsics>& intrinsics();
  void set_intrinsics(const std::optional<domain::frame::TrajectoryIntrinsics>& intrinsics);
  std::size_t nearest_sample() const;
  void set_nearest_sample(std::size_t nearest_sample);
  double time_difference() const;
  void set_time_difference(double time_difference);

 private:
  std::size_t frame_index_ = 0;
  TrajectoryMatchKind kind_ = TrajectoryMatchKind::kName;
  Eigen::Matrix4d world_from_camera_ = Eigen::Matrix4d::Identity();
  std::optional<domain::frame::TrajectoryIntrinsics> intrinsics_;
  std::size_t nearest_sample_ = 0;
  double time_difference_ = 0.0;
};

class TrajectoryFrameSkip {
 public:
  std::size_t frame_index() const;
  void set_frame_index(std::size_t frame_index);
  TrajectoryMatchSkipReason reason() const;
  void set_reason(TrajectoryMatchSkipReason reason);

 private:
  std::size_t frame_index_ = 0;
  TrajectoryMatchSkipReason reason_ = TrajectoryMatchSkipReason::kNoSample;
};

class TrajectoryFrameMatchResult {
 public:
  const std::vector<TrajectoryFrameMatch>& matches() const;
  std::vector<TrajectoryFrameMatch>& matches();
  void set_matches(const std::vector<TrajectoryFrameMatch>& matches);
  const std::vector<TrajectoryFrameSkip>& skips() const;
  std::vector<TrajectoryFrameSkip>& skips();
  void set_skips(const std::vector<TrajectoryFrameSkip>& skips);

 private:
  std::vector<TrajectoryFrameMatch> matches_;
  std::vector<TrajectoryFrameSkip> skips_;
};

class TrajectoryFrameMatchCalculator {
 public:
  static std::shared_ptr<TrajectoryFrameMatchResult> Run(
      const std::vector<TrajectoryFrame>& frames, const domain::frame::CameraTrajectory& trajectory,
      const TrajectoryFrameMatchOptions& options = {});

 private:
  static TrajectoryFrameMatch CreateMatch(
      std::size_t frame_index, TrajectoryMatchKind kind, const Eigen::Matrix4d& world_from_camera,
      const std::optional<domain::frame::TrajectoryIntrinsics>& intrinsics,
      std::size_t nearest_sample, double time_difference);
  static TrajectoryFrameSkip CreateSkip(std::size_t frame_index, TrajectoryMatchSkipReason reason);
  static Eigen::Matrix4d Interpolate(const Eigen::Matrix4d& from, const Eigen::Matrix4d& to,
                                     double fraction);

  static constexpr double kExactTime_ = 1e-6;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_REGISTRATION_TRAJECTORY_FRAME_MATCH_CALCULATOR_H_

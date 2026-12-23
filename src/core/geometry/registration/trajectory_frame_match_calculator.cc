#include "core/geometry/registration/trajectory_frame_match_calculator.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace phase::core::geometry {

const std::string& TrajectoryFrame::name() const {
  return name_;
}

void TrajectoryFrame::set_name(const std::string& name) {
  name_ = name;
}

const std::optional<double>& TrajectoryFrame::timestamp() const {
  return timestamp_;
}

void TrajectoryFrame::set_timestamp(const std::optional<double>& timestamp) {
  timestamp_ = timestamp;
}

double TrajectoryFrameMatchOptions::time_tolerance() const {
  return time_tolerance_;
}

void TrajectoryFrameMatchOptions::set_time_tolerance(double time_tolerance) {
  time_tolerance_ = time_tolerance;
}

double TrajectoryFrameMatchOptions::time_offset() const {
  return time_offset_;
}

void TrajectoryFrameMatchOptions::set_time_offset(double time_offset) {
  time_offset_ = time_offset;
}

std::size_t TrajectoryFrameMatch::frame_index() const {
  return frame_index_;
}

void TrajectoryFrameMatch::set_frame_index(std::size_t frame_index) {
  frame_index_ = frame_index;
}

TrajectoryMatchKind TrajectoryFrameMatch::kind() const {
  return kind_;
}

void TrajectoryFrameMatch::set_kind(TrajectoryMatchKind kind) {
  kind_ = kind;
}

const Eigen::Matrix4d& TrajectoryFrameMatch::world_from_camera() const {
  return world_from_camera_;
}

Eigen::Matrix4d& TrajectoryFrameMatch::world_from_camera() {
  return world_from_camera_;
}

void TrajectoryFrameMatch::set_world_from_camera(const Eigen::Matrix4d& world_from_camera) {
  world_from_camera_ = world_from_camera;
}

const std::optional<domain::frame::TrajectoryIntrinsics>& TrajectoryFrameMatch::intrinsics() const {
  return intrinsics_;
}

std::optional<domain::frame::TrajectoryIntrinsics>& TrajectoryFrameMatch::intrinsics() {
  return intrinsics_;
}

void TrajectoryFrameMatch::set_intrinsics(
    const std::optional<domain::frame::TrajectoryIntrinsics>& intrinsics) {
  intrinsics_ = intrinsics;
}

std::size_t TrajectoryFrameMatch::nearest_sample() const {
  return nearest_sample_;
}

void TrajectoryFrameMatch::set_nearest_sample(std::size_t nearest_sample) {
  nearest_sample_ = nearest_sample;
}

double TrajectoryFrameMatch::time_difference() const {
  return time_difference_;
}

void TrajectoryFrameMatch::set_time_difference(double time_difference) {
  time_difference_ = time_difference;
}

std::size_t TrajectoryFrameSkip::frame_index() const {
  return frame_index_;
}

void TrajectoryFrameSkip::set_frame_index(std::size_t frame_index) {
  frame_index_ = frame_index;
}

TrajectoryMatchSkipReason TrajectoryFrameSkip::reason() const {
  return reason_;
}

void TrajectoryFrameSkip::set_reason(TrajectoryMatchSkipReason reason) {
  reason_ = reason;
}

const std::vector<TrajectoryFrameMatch>& TrajectoryFrameMatchResult::matches() const {
  return matches_;
}

std::vector<TrajectoryFrameMatch>& TrajectoryFrameMatchResult::matches() {
  return matches_;
}

void TrajectoryFrameMatchResult::set_matches(const std::vector<TrajectoryFrameMatch>& matches) {
  matches_ = matches;
}

const std::vector<TrajectoryFrameSkip>& TrajectoryFrameMatchResult::skips() const {
  return skips_;
}

std::vector<TrajectoryFrameSkip>& TrajectoryFrameMatchResult::skips() {
  return skips_;
}

void TrajectoryFrameMatchResult::set_skips(const std::vector<TrajectoryFrameSkip>& skips) {
  skips_ = skips;
}

std::shared_ptr<TrajectoryFrameMatchResult> TrajectoryFrameMatchCalculator::Run(
    const std::vector<TrajectoryFrame>& frames, const domain::frame::CameraTrajectory& trajectory,
    const TrajectoryFrameMatchOptions& options) {
  const double time_tolerance = options.time_tolerance();
  const double time_offset = options.time_offset();
  if (!std::isfinite(time_tolerance) || time_tolerance < 0.0 || !std::isfinite(time_offset)) {
    return nullptr;
  }
  const std::vector<domain::frame::TrajectorySample>& samples = trajectory.samples();
  std::map<std::string, std::size_t> by_name;
  std::vector<double> times;
  times.reserve(samples.size());
  for (std::size_t index = 0; index < samples.size(); ++index) {
    if (!samples[index].name().empty()) {
      by_name.emplace(samples[index].name(), index);
    }
    times.push_back(samples[index].time_s());
  }

  std::shared_ptr<TrajectoryFrameMatchResult> result =
      std::make_shared<TrajectoryFrameMatchResult>();
  std::vector<TrajectoryFrameMatch>& matches = result->matches();
  std::vector<TrajectoryFrameSkip>& skips = result->skips();
  for (std::size_t frame_index = 0; frame_index < frames.size(); ++frame_index) {
    const TrajectoryFrame& frame = frames[frame_index];
    const std::map<std::string, std::size_t>::const_iterator named = by_name.find(frame.name());
    if (named != by_name.end()) {
      const domain::frame::TrajectorySample& sample = samples[named->second];
      matches.push_back(CreateMatch(frame_index, TrajectoryMatchKind::kName,
                                    sample.world_from_camera(), sample.intrinsics(), named->second,
                                    0.0));
      continue;
    }
    const std::optional<double>& timestamp = frame.timestamp();
    if (!timestamp.has_value() || samples.size() < 2) {
      skips.push_back(CreateSkip(frame_index, TrajectoryMatchSkipReason::kNoSample));
      continue;
    }
    const double time = *timestamp + time_offset;
    const std::vector<double>::const_iterator after =
        std::lower_bound(times.begin(), times.end(), time);
    const std::size_t upper = static_cast<std::size_t>(after - times.begin());
    std::size_t nearest = 0;
    if (upper == 0) {
      nearest = 0;
    } else if (upper == times.size()) {
      nearest = times.size() - 1;
    } else {
      nearest = (time - times[upper - 1] <= times[upper] - time) ? upper - 1 : upper;
    }
    const double difference = time - times[nearest];
    const domain::frame::TrajectorySample& closest = samples[nearest];
    if (std::abs(difference) <= kExactTime_) {
      matches.push_back(CreateMatch(frame_index, TrajectoryMatchKind::kExactTime,
                                    closest.world_from_camera(), closest.intrinsics(), nearest,
                                    difference));
      continue;
    }
    if (upper > 0 && upper < times.size() &&
        times[upper] - times[upper - 1] <= 2.0 * time_tolerance) {
      const double fraction = (time - times[upper - 1]) / (times[upper] - times[upper - 1]);
      matches.push_back(CreateMatch(frame_index, TrajectoryMatchKind::kInterpolated,
                                    Interpolate(samples[upper - 1].world_from_camera(),
                                                samples[upper].world_from_camera(), fraction),
                                    closest.intrinsics(), nearest, difference));
      continue;
    }
    if (std::abs(difference) <= time_tolerance) {
      matches.push_back(CreateMatch(frame_index, TrajectoryMatchKind::kNearest,
                                    closest.world_from_camera(), closest.intrinsics(), nearest,
                                    difference));
      continue;
    }
    skips.push_back(CreateSkip(frame_index, TrajectoryMatchSkipReason::kOutOfTolerance));
  }
  return result;
}

TrajectoryFrameMatch TrajectoryFrameMatchCalculator::CreateMatch(
    std::size_t frame_index, TrajectoryMatchKind kind, const Eigen::Matrix4d& world_from_camera,
    const std::optional<domain::frame::TrajectoryIntrinsics>& intrinsics,
    std::size_t nearest_sample, double time_difference) {
  TrajectoryFrameMatch match;
  match.set_frame_index(frame_index);
  match.set_kind(kind);
  match.set_world_from_camera(world_from_camera);
  match.set_intrinsics(intrinsics);
  match.set_nearest_sample(nearest_sample);
  match.set_time_difference(time_difference);
  return match;
}

TrajectoryFrameSkip TrajectoryFrameMatchCalculator::CreateSkip(std::size_t frame_index,
                                                               TrajectoryMatchSkipReason reason) {
  TrajectoryFrameSkip skip;
  skip.set_frame_index(frame_index);
  skip.set_reason(reason);
  return skip;
}

Eigen::Matrix4d TrajectoryFrameMatchCalculator::Interpolate(const Eigen::Matrix4d& from,
                                                            const Eigen::Matrix4d& to,
                                                            double fraction) {
  const Eigen::Quaterniond from_rotation(Eigen::Matrix3d(from.topLeftCorner<3, 3>()));
  const Eigen::Quaterniond to_rotation(Eigen::Matrix3d(to.topLeftCorner<3, 3>()));
  Eigen::Matrix4d pose = Eigen::Matrix4d::Identity();
  pose.topLeftCorner<3, 3>() =
      from_rotation.normalized().slerp(fraction, to_rotation.normalized()).toRotationMatrix();
  pose.topRightCorner<3, 1>() =
      (1.0 - fraction) * from.topRightCorner<3, 1>() + fraction * to.topRightCorner<3, 1>();
  return pose;
}

}  // namespace phase::core::geometry

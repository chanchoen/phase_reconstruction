#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_GLOBAL_POSITIONING_PROBLEM_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_GLOBAL_POSITIONING_PROBLEM_H_

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

#include "core/geometry/structure_from_motion/normalized_keypoint_calculator.h"
#include "domain/sfm/sfm_reconstruction.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::infrastructure::sfm {

template <typename ScalarType>
class GlobalPositioningProblem {
 public:
  using Scalar = ScalarType;
  static constexpr int kResidualSize_ = 3;
  static constexpr int kCameraSize_ = 3;
  static constexpr int kSharedSize_ = 1;
  static constexpr std::size_t kMinTrackLength_ = 3;
  static constexpr double kMinDiagonal_ = 1e-6;

  using Vector3 = Eigen::Matrix<Scalar, 3, 1>;
  using Matrix3 = Eigen::Matrix<Scalar, 3, 3>;
  using Vector = Eigen::Matrix<Scalar, Eigen::Dynamic, 1>;

  GlobalPositioningProblem(const domain::sfm::SfmReconstruction& reconstruction, double huber_scale)
      : huber_scale_(huber_scale) {
    const domain::sfm::TrackSet& tracks = reconstruction.tracks();
    const std::vector<Eigen::Vector3d> rays = CalculateRays(reconstruction);
    std::vector<std::int64_t> camera_of_image(reconstruction.ImageCount(), -1);
    for (std::size_t image = 0; image < reconstruction.ImageCount(); ++image) {
      if (reconstruction.is_registered()[image] == 0) {
        continue;
      }
      camera_of_image[image] = static_cast<std::int64_t>(image_of_camera_.size());
      image_of_camera_.push_back(image);
      const Eigen::Matrix3d& rotation = reconstruction.rotations_camera_from_world()[image];
      state_.centers.push_back(
          (-rotation.transpose() * reconstruction.translations_camera_from_world()
                                       .row(static_cast<Eigen::Index>(image))
                                       .transpose())
              .template cast<Scalar>());
    }
    point_offsets_.push_back(0);
    for (std::size_t track = 0; track < tracks.TrackCount(); ++track) {
      std::size_t length = 0;
      for (std::uint32_t observation = tracks.track_offsets()[track];
           observation < tracks.track_offsets()[track + 1]; ++observation) {
        length += camera_of_image[tracks.image_indices()[observation]] >= 0 ? 1 : 0;
      }
      if (length < kMinTrackLength_) {
        continue;
      }
      for (std::uint32_t observation = tracks.track_offsets()[track];
           observation < tracks.track_offsets()[track + 1]; ++observation) {
        const std::uint32_t image = tracks.image_indices()[observation];
        if (camera_of_image[image] < 0) {
          continue;
        }
        camera_of_observation_.push_back(static_cast<std::uint32_t>(camera_of_image[image]));
        point_of_observation_.push_back(static_cast<std::uint32_t>(track_of_point_.size()));
        directions_.push_back(
            (reconstruction.rotations_camera_from_world()[image].transpose() * rays[observation])
                .template cast<Scalar>());
      }
      track_of_point_.push_back(track);
      state_.points.push_back(reconstruction.point_positions()
                                  .row(static_cast<Eigen::Index>(track))
                                  .transpose()
                                  .template cast<Scalar>());
      point_offsets_.push_back(camera_of_observation_.size());
    }
    state_.scales.assign(camera_of_observation_.size(), Scalar{1});
    previous_ = state_;
  }

  std::size_t observation_count() const { return camera_of_observation_.size(); }
  std::size_t camera_count() const { return image_of_camera_.size(); }
  std::size_t shared_count() const { return 0; }
  std::size_t point_count() const { return track_of_point_.size(); }
  std::size_t camera_of(std::size_t observation) const {
    return camera_of_observation_[observation];
  }
  std::size_t point_of(std::size_t observation) const { return point_of_observation_[observation]; }
  std::size_t point_begin(std::size_t point) const { return point_offsets_[point]; }
  std::size_t point_end(std::size_t point) const { return point_offsets_[point + 1]; }
  std::size_t shared_of_camera(std::size_t) const { return 0; }

  void Prepare(Scalar damping) { damping_ = damping; }

  bool Linearize(std::size_t observation, Eigen::Matrix<Scalar, 3, 1>* residual,
                 Eigen::Matrix<Scalar, 3, 3>* camera_jacobian,
                 Eigen::Matrix<Scalar, 3, 1>* shared_jacobian,
                 Eigen::Matrix<Scalar, 3, 3>* point_jacobian) const {
    const Elimination elimination = Eliminate(observation);
    const Scalar scale = state_.scales[observation];
    const Scalar squared_length = elimination.offset.squaredNorm();
    Matrix3 root = Matrix3::Identity();
    if (squared_length > Scalar{0}) {
      const Scalar kept = elimination.curvature / elimination.damped_curvature;
      const Scalar removed = Scalar{1} - std::sqrt(std::max(Scalar{0}, Scalar{1} - kept));
      root -= (removed / squared_length) * elimination.offset * elimination.offset.transpose();
    }
    root *= std::sqrt(elimination.weight);
    *residual = root * elimination.error;
    *camera_jacobian = scale * root;
    *point_jacobian = -scale * root;
    shared_jacobian->setZero();
    return true;
  }

  double Cost(std::size_t observation) const {
    const Vector3 error =
        directions_[observation] -
        state_.scales[observation] * (state_.points[point_of_observation_[observation]] -
                                      state_.centers[camera_of_observation_[observation]]);
    return HuberCost(static_cast<double>(error.squaredNorm()));
  }

  void Update(const Eigen::Ref<const Vector>& camera_steps, const Eigen::Ref<const Vector>&,
              const Eigen::Ref<const Vector>& point_steps) {
    previous_ = state_;
    scale_steps_.resize(observation_count());
    for (std::size_t observation = 0; observation < observation_count(); ++observation) {
      const Elimination elimination = Eliminate(observation);
      const Vector3 moved =
          elimination.error + previous_.scales[observation] *
                                  (camera_steps.template segment<3>(static_cast<Eigen::Index>(
                                       camera_of_observation_[observation] * 3)) -
                                   point_steps.template segment<3>(static_cast<Eigen::Index>(
                                       point_of_observation_[observation] * 3)));
      scale_steps_[observation] =
          elimination.weight * elimination.offset.dot(moved) / elimination.damped_curvature;
    }
    for (std::size_t observation = 0; observation < observation_count(); ++observation) {
      state_.scales[observation] += scale_steps_[observation];
    }
    for (std::size_t camera = 0; camera < camera_count(); ++camera) {
      state_.centers[camera] +=
          camera_steps.template segment<3>(static_cast<Eigen::Index>(camera * 3));
    }
    for (std::size_t point = 0; point < point_count(); ++point) {
      state_.points[point] += point_steps.template segment<3>(static_cast<Eigen::Index>(point * 3));
    }
  }

  void Revert() { state_ = previous_; }

  void Write(domain::sfm::SfmReconstruction* reconstruction) const {
    for (std::size_t camera = 0; camera < camera_count(); ++camera) {
      const std::size_t image = image_of_camera_[camera];
      reconstruction->translations_camera_from_world().row(static_cast<Eigen::Index>(image)) =
          (-reconstruction->rotations_camera_from_world()[image] *
           state_.centers[camera].template cast<double>())
              .transpose();
    }
    for (std::size_t point = 0; point < point_count(); ++point) {
      reconstruction->point_positions().row(static_cast<Eigen::Index>(track_of_point_[point])) =
          state_.points[point].transpose().template cast<double>();
    }
  }

 private:
  struct State {
    std::vector<Vector3> centers;
    std::vector<Vector3> points;
    std::vector<Scalar> scales;
  };

  struct Elimination {
    Vector3 offset = Vector3::Zero();
    Vector3 error = Vector3::Zero();
    Scalar weight = 1;
    Scalar curvature = 0;
    Scalar damped_curvature = 1;
  };

  static std::vector<Eigen::Vector3d> CalculateRays(
      const domain::sfm::SfmReconstruction& reconstruction) {
    const domain::sfm::TrackSet& tracks = reconstruction.tracks();
    std::vector<Eigen::Vector3d> rays(tracks.ObservationCount(), Eigen::Vector3d::UnitZ());
    for (std::size_t camera = 0; camera < reconstruction.cameras().size(); ++camera) {
      std::vector<std::size_t> members;
      for (std::size_t observation = 0; observation < tracks.ObservationCount(); ++observation) {
        if (reconstruction.image_camera_indices()[tracks.image_indices()[observation]] == camera) {
          members.push_back(observation);
        }
      }
      Eigen::Matrix<float, Eigen::Dynamic, 2> keypoints(static_cast<Eigen::Index>(members.size()),
                                                        2);
      for (std::size_t member = 0; member < members.size(); ++member) {
        keypoints.row(static_cast<Eigen::Index>(member)) =
            tracks.positions().row(static_cast<Eigen::Index>(members[member]));
      }
      const std::optional<Eigen::Matrix<double, Eigen::Dynamic, 2>> normalized =
          core::geometry::NormalizedKeypointCalculator::Run(reconstruction.cameras()[camera],
                                                            keypoints);
      if (!normalized) {
        throw std::invalid_argument("Global positioning does not support this camera model.");
      }
      for (std::size_t member = 0; member < members.size(); ++member) {
        rays[members[member]] =
            Eigen::Vector3d((*normalized)(static_cast<Eigen::Index>(member), 0),
                            (*normalized)(static_cast<Eigen::Index>(member), 1), 1.0)
                .normalized();
      }
    }
    return rays;
  }

  Elimination Eliminate(std::size_t observation) const {
    Elimination elimination;
    elimination.offset = state_.points[point_of_observation_[observation]] -
                         state_.centers[camera_of_observation_[observation]];
    elimination.error = directions_[observation] - state_.scales[observation] * elimination.offset;
    elimination.weight =
        static_cast<Scalar>(HuberWeight(static_cast<double>(elimination.error.squaredNorm())));
    elimination.curvature = elimination.weight * elimination.offset.squaredNorm();
    elimination.damped_curvature =
        std::max(elimination.curvature, static_cast<Scalar>(kMinDiagonal_)) *
        (Scalar{1} + damping_);
    return elimination;
  }

  double HuberWeight(double squared_error) const {
    const double error = std::sqrt(squared_error);
    return error <= huber_scale_ ? 1.0 : huber_scale_ / error;
  }

  double HuberCost(double squared_error) const {
    const double error = std::sqrt(squared_error);
    return error <= huber_scale_ ? squared_error
                                 : 2.0 * huber_scale_ * error - huber_scale_ * huber_scale_;
  }

  double huber_scale_;
  Scalar damping_ = 0;
  std::vector<std::size_t> image_of_camera_;
  std::vector<std::uint32_t> camera_of_observation_;
  std::vector<std::uint32_t> point_of_observation_;
  std::vector<Vector3> directions_;
  std::vector<std::size_t> point_offsets_;
  std::vector<std::size_t> track_of_point_;
  std::vector<Scalar> scale_steps_;
  State state_;
  State previous_;
};

}  // namespace phase::infrastructure::sfm

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_GLOBAL_POSITIONING_PROBLEM_H_

#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_BUNDLE_ADJUSTMENT_PROBLEM_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_BUNDLE_ADJUSTMENT_PROBLEM_H_

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include "domain/sfm/sfm_reconstruction.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::infrastructure::sfm {

template <typename ScalarType>
class BundleAdjustmentProblem {
 public:
  using Scalar = ScalarType;
  static constexpr int kResidualSize_ = 2;
  static constexpr int kCameraSize_ = 6;
  static constexpr int kSharedSize_ = 2;
  static constexpr std::size_t kMinTrackLength_ = 2;
  static constexpr double kMinDepth_ = 1e-6;
  static constexpr double kBehindCameraResidualPixels_ = 1000.0;

  using Vector3 = Eigen::Matrix<Scalar, 3, 1>;
  using Matrix3 = Eigen::Matrix<Scalar, 3, 3>;
  using Vector = Eigen::Matrix<Scalar, Eigen::Dynamic, 1>;

  BundleAdjustmentProblem(const domain::sfm::SfmReconstruction& reconstruction, double huber_scale)
      : huber_scale_(huber_scale) {
    const domain::sfm::TrackSet& tracks = reconstruction.tracks();
    std::vector<std::int64_t> camera_of_image(reconstruction.ImageCount(), -1);
    for (std::size_t image = 0; image < reconstruction.ImageCount(); ++image) {
      if (reconstruction.is_registered()[image] == 0) {
        continue;
      }
      camera_of_image[image] = static_cast<std::int64_t>(image_of_camera_.size());
      image_of_camera_.push_back(image);
      state_.rotations.emplace_back(
          reconstruction.rotations_camera_from_world()[image].template cast<Scalar>());
      state_.translations.push_back(reconstruction.translations_camera_from_world()
                                        .row(static_cast<Eigen::Index>(image))
                                        .transpose()
                                        .template cast<Scalar>());
      shared_of_camera_.push_back(reconstruction.image_camera_indices()[image]);
    }
    for (const auto& camera : reconstruction.cameras()) {
      state_.intrinsics.push_back(ReadIntrinsics(camera));
      models_.push_back(camera.model());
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
        const std::int64_t camera = camera_of_image[tracks.image_indices()[observation]];
        if (camera < 0) {
          continue;
        }
        camera_of_observation_.push_back(static_cast<std::uint32_t>(camera));
        point_of_observation_.push_back(static_cast<std::uint32_t>(track_of_point_.size()));
        measurements_.emplace_back(tracks.positions()(observation, 0),
                                   tracks.positions()(observation, 1));
      }
      track_of_point_.push_back(track);
      state_.points.push_back(reconstruction.point_positions()
                                  .row(static_cast<Eigen::Index>(track))
                                  .transpose()
                                  .template cast<Scalar>());
      point_offsets_.push_back(camera_of_observation_.size());
    }
    previous_ = state_;
  }

  std::size_t observation_count() const { return camera_of_observation_.size(); }
  std::size_t camera_count() const { return image_of_camera_.size(); }
  std::size_t shared_count() const { return models_.size(); }
  std::size_t point_count() const { return track_of_point_.size(); }
  std::size_t camera_of(std::size_t observation) const {
    return camera_of_observation_[observation];
  }
  std::size_t point_of(std::size_t observation) const { return point_of_observation_[observation]; }
  std::size_t point_begin(std::size_t point) const { return point_offsets_[point]; }
  std::size_t point_end(std::size_t point) const { return point_offsets_[point + 1]; }
  std::size_t shared_of_camera(std::size_t camera) const { return shared_of_camera_[camera]; }

  void Prepare(Scalar) {}

  bool Linearize(std::size_t observation, Eigen::Matrix<Scalar, 2, 1>* residual,
                 Eigen::Matrix<Scalar, 2, 6>* camera_jacobian,
                 Eigen::Matrix<Scalar, 2, 2>* shared_jacobian,
                 Eigen::Matrix<Scalar, 2, 3>* point_jacobian) const {
    const std::size_t camera = camera_of_observation_[observation];
    const std::size_t shared = shared_of_camera_[camera];
    const Intrinsics& intrinsics = state_.intrinsics[shared];
    const Matrix3 rotation = state_.rotations[camera].toRotationMatrix();
    const Vector3 in_camera =
        rotation * state_.points[point_of_observation_[observation]] + state_.translations[camera];
    if (!(in_camera(2) > static_cast<Scalar>(kMinDepth_))) {
      return false;
    }
    const Scalar inverse_depth = Scalar{1} / in_camera(2);
    const Scalar u = in_camera(0) * inverse_depth;
    const Scalar v = in_camera(1) * inverse_depth;
    const Scalar squared_radius = u * u + v * v;
    const Scalar distortion = Scalar{1} + intrinsics.radial * squared_radius;
    Eigen::Matrix<Scalar, 2, 1> error(
        intrinsics.focal_x * distortion * u + intrinsics.center_x - measurements_[observation](0),
        intrinsics.focal_y * distortion * v + intrinsics.center_y - measurements_[observation](1));
    Eigen::Matrix<Scalar, 2, 2> by_normalized;
    by_normalized << intrinsics.focal_x * (distortion + Scalar{2} * intrinsics.radial * u * u),
        intrinsics.focal_x * Scalar{2} * intrinsics.radial * u * v,
        intrinsics.focal_y * Scalar{2} * intrinsics.radial * u * v,
        intrinsics.focal_y * (distortion + Scalar{2} * intrinsics.radial * v * v);
    Eigen::Matrix<Scalar, 2, 3> normalized_by_point;
    normalized_by_point << inverse_depth, Scalar{0}, -u * inverse_depth, Scalar{0}, inverse_depth,
        -v * inverse_depth;
    const Eigen::Matrix<Scalar, 2, 3> by_point = by_normalized * normalized_by_point;
    Matrix3 cross;
    cross << Scalar{0}, -in_camera(2), in_camera(1), in_camera(2), Scalar{0}, -in_camera(0),
        -in_camera(1), in_camera(0), Scalar{0};
    const Scalar weight = std::sqrt(HuberWeight(static_cast<double>(error.squaredNorm())));
    *residual = weight * error;
    camera_jacobian->template leftCols<3>() = -weight * by_point * cross;
    camera_jacobian->template rightCols<3>() = weight * by_point;
    *point_jacobian = weight * by_point * rotation;
    *shared_jacobian =
        weight * SharedJacobian(models_[shared], intrinsics, u, v, squared_radius, distortion);
    return true;
  }

  double Cost(std::size_t observation) const {
    const std::size_t camera = camera_of_observation_[observation];
    const Intrinsics& intrinsics = state_.intrinsics[shared_of_camera_[camera]];
    const Vector3 in_camera =
        state_.rotations[camera] * state_.points[point_of_observation_[observation]] +
        state_.translations[camera];
    if (!(in_camera(2) > static_cast<Scalar>(kMinDepth_))) {
      return HuberCost(kBehindCameraResidualPixels_ * kBehindCameraResidualPixels_);
    }
    const Scalar u = in_camera(0) / in_camera(2);
    const Scalar v = in_camera(1) / in_camera(2);
    const Scalar distortion = Scalar{1} + intrinsics.radial * (u * u + v * v);
    const double error_x = static_cast<double>(intrinsics.focal_x * distortion * u +
                                               intrinsics.center_x - measurements_[observation](0));
    const double error_y = static_cast<double>(intrinsics.focal_y * distortion * v +
                                               intrinsics.center_y - measurements_[observation](1));
    return HuberCost(error_x * error_x + error_y * error_y);
  }

  void Update(const Eigen::Ref<const Vector>& camera_steps,
              const Eigen::Ref<const Vector>& shared_steps,
              const Eigen::Ref<const Vector>& point_steps) {
    previous_ = state_;
    for (std::size_t camera = 0; camera < camera_count(); ++camera) {
      const Vector3 rotation_step =
          camera_steps.template segment<3>(static_cast<Eigen::Index>(camera * kCameraSize_));
      const Scalar angle = rotation_step.norm();
      const Eigen::Quaternion<Scalar> turn =
          angle > Scalar{0}
              ? Eigen::Quaternion<Scalar>(Eigen::AngleAxis<Scalar>(angle, rotation_step / angle))
              : Eigen::Quaternion<Scalar>::Identity();
      state_.rotations[camera] = (turn * state_.rotations[camera]).normalized();
      state_.translations[camera] =
          turn * state_.translations[camera] +
          camera_steps.template segment<3>(static_cast<Eigen::Index>(camera * kCameraSize_ + 3));
    }
    for (std::size_t shared = 0; shared < shared_count(); ++shared) {
      ApplySharedStep(models_[shared], shared_steps(static_cast<Eigen::Index>(shared * 2)),
                      shared_steps(static_cast<Eigen::Index>(shared * 2 + 1)),
                      &state_.intrinsics[shared]);
    }
    for (std::size_t point = 0; point < point_count(); ++point) {
      state_.points[point] += point_steps.template segment<3>(static_cast<Eigen::Index>(point * 3));
    }
  }

  void Revert() { state_ = previous_; }

  void Write(domain::sfm::SfmReconstruction* reconstruction) const {
    for (std::size_t camera = 0; camera < camera_count(); ++camera) {
      const std::size_t image = image_of_camera_[camera];
      reconstruction->rotations_camera_from_world()[image] =
          state_.rotations[camera].toRotationMatrix().template cast<double>();
      reconstruction->translations_camera_from_world().row(static_cast<Eigen::Index>(image)) =
          state_.translations[camera].transpose().template cast<double>();
    }
    for (std::size_t point = 0; point < point_count(); ++point) {
      reconstruction->point_positions().row(static_cast<Eigen::Index>(track_of_point_[point])) =
          state_.points[point].transpose().template cast<double>();
    }
    for (std::size_t shared = 0; shared < shared_count(); ++shared) {
      WriteIntrinsics(state_.intrinsics[shared], &reconstruction->cameras()[shared]);
    }
  }

 private:
  struct Intrinsics {
    Scalar focal_x = 1;
    Scalar focal_y = 1;
    Scalar center_x = 0;
    Scalar center_y = 0;
    Scalar radial = 0;
  };

  struct State {
    std::vector<Eigen::Quaternion<Scalar>> rotations;
    std::vector<Vector3> translations;
    std::vector<Vector3> points;
    std::vector<Intrinsics> intrinsics;
  };

  static Intrinsics ReadIntrinsics(const domain::frame::SparseCamera& camera) {
    const std::vector<double>& params = camera.params();
    Intrinsics intrinsics;
    switch (camera.model()) {
      case domain::frame::SparseCameraModel::kSimplePinhole:
      case domain::frame::SparseCameraModel::kSimpleRadial:
        intrinsics.focal_x = static_cast<Scalar>(params[0]);
        intrinsics.focal_y = static_cast<Scalar>(params[0]);
        intrinsics.center_x = static_cast<Scalar>(params[1]);
        intrinsics.center_y = static_cast<Scalar>(params[2]);
        intrinsics.radial = camera.model() == domain::frame::SparseCameraModel::kSimpleRadial
                                ? static_cast<Scalar>(params[3])
                                : Scalar{0};
        return intrinsics;
      case domain::frame::SparseCameraModel::kPinhole:
        intrinsics.focal_x = static_cast<Scalar>(params[0]);
        intrinsics.focal_y = static_cast<Scalar>(params[1]);
        intrinsics.center_x = static_cast<Scalar>(params[2]);
        intrinsics.center_y = static_cast<Scalar>(params[3]);
        return intrinsics;
      default:
        throw std::invalid_argument(
            "Bundle adjustment supports the SIMPLE_PINHOLE, PINHOLE and SIMPLE_RADIAL models.");
    }
  }

  static void WriteIntrinsics(const Intrinsics& intrinsics, domain::frame::SparseCamera* camera) {
    std::vector<double>& params = camera->params();
    params[0] = static_cast<double>(intrinsics.focal_x);
    if (camera->model() == domain::frame::SparseCameraModel::kPinhole) {
      params[1] = static_cast<double>(intrinsics.focal_y);
    }
    if (camera->model() == domain::frame::SparseCameraModel::kSimpleRadial) {
      params[3] = static_cast<double>(intrinsics.radial);
    }
  }

  static Eigen::Matrix<Scalar, 2, 2> SharedJacobian(domain::frame::SparseCameraModel model,
                                                    const Intrinsics& intrinsics, Scalar u,
                                                    Scalar v, Scalar squared_radius,
                                                    Scalar distortion) {
    Eigen::Matrix<Scalar, 2, 2> jacobian = Eigen::Matrix<Scalar, 2, 2>::Zero();
    switch (model) {
      case domain::frame::SparseCameraModel::kSimpleRadial:
        jacobian << distortion * u, intrinsics.focal_x * u * squared_radius, distortion * v,
            intrinsics.focal_y * v * squared_radius;
        break;
      case domain::frame::SparseCameraModel::kPinhole:
        jacobian << u, Scalar{0}, Scalar{0}, v;
        break;
      default:
        jacobian << u, Scalar{0}, v, Scalar{0};
        break;
    }
    return jacobian;
  }

  static void ApplySharedStep(domain::frame::SparseCameraModel model, Scalar first, Scalar second,
                              Intrinsics* intrinsics) {
    intrinsics->focal_x += first;
    if (model == domain::frame::SparseCameraModel::kPinhole) {
      intrinsics->focal_y += second;
      return;
    }
    intrinsics->focal_y += first;
    if (model == domain::frame::SparseCameraModel::kSimpleRadial) {
      intrinsics->radial += second;
    }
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
  std::vector<std::size_t> image_of_camera_;
  std::vector<std::size_t> shared_of_camera_;
  std::vector<domain::frame::SparseCameraModel> models_;
  std::vector<std::uint32_t> camera_of_observation_;
  std::vector<std::uint32_t> point_of_observation_;
  std::vector<Eigen::Matrix<Scalar, 2, 1>> measurements_;
  std::vector<std::size_t> point_offsets_;
  std::vector<std::size_t> track_of_point_;
  State state_;
  State previous_;
};

}  // namespace phase::infrastructure::sfm

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_BUNDLE_ADJUSTMENT_PROBLEM_H_

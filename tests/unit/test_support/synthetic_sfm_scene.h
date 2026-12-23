#ifndef TEST_UNIT_TEST_SUPPORT_SYNTHETIC_SFM_SCENE_H_
#define TEST_UNIT_TEST_SUPPORT_SYNTHETIC_SFM_SCENE_H_

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "domain/sfm/sfm_reconstruction.h"
#include "domain/sfm/view_graph.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::test_support {

struct SyntheticSfmSceneOptions {
  std::size_t image_count = 8;
  std::size_t point_count = 60;
  double focal_length = 500.0;
  double radial_distortion = 0.0;
  bool uses_opencv_model = false;
  double second_radial_distortion = 0.0;
  double first_tangential_distortion = 0.0;
  double second_tangential_distortion = 0.0;
  double noise_pixels = 0.0;
  std::uint32_t seed = 7;
};

struct SyntheticSfmScene {
  std::vector<Eigen::Matrix3d> rotations_camera_from_world;
  std::vector<Eigen::Vector3d> translations_camera_from_world;
  Eigen::Matrix<double, Eigen::Dynamic, 3> points;
  domain::sfm::ViewGraph graph;
};

inline Eigen::Matrix3d SyntheticCrossMatrix(const Eigen::Vector3d& vector) {
  Eigen::Matrix3d matrix;
  matrix << 0.0, -vector(2), vector(1), vector(2), 0.0, -vector(0), -vector(1), vector(0), 0.0;
  return matrix;
}

inline SyntheticSfmScene MakeSyntheticSfmScene(const SyntheticSfmSceneOptions& options) {
  constexpr double kWidth = 640.0;
  constexpr double kHeight = 480.0;
  std::mt19937 generator(options.seed);
  std::uniform_real_distribution<double> unit(-1.0, 1.0);
  std::normal_distribution<double> noise(0.0, 1.0);
  SyntheticSfmScene scene;
  scene.points.resize(static_cast<Eigen::Index>(options.point_count), 3);
  for (Eigen::Index point = 0; point < scene.points.rows(); ++point) {
    scene.points.row(point) = Eigen::RowVector3d(unit(generator), unit(generator), unit(generator));
  }
  domain::frame::SparseCamera camera;
  camera.set_camera_id(1);
  camera.set_model(domain::frame::SparseCameraModel::kSimpleRadial);
  camera.set_width(static_cast<std::uint64_t>(kWidth));
  camera.set_height(static_cast<std::uint64_t>(kHeight));
  camera.set_params({options.focal_length, 0.5 * kWidth, 0.5 * kHeight, options.radial_distortion});
  if (options.uses_opencv_model) {
    camera.set_model(domain::frame::SparseCameraModel::kOpencv);
    camera.set_params({options.focal_length, options.focal_length, 0.5 * kWidth, 0.5 * kHeight,
                       options.radial_distortion, options.second_radial_distortion,
                       options.first_tangential_distortion, options.second_tangential_distortion});
  }
  scene.graph.cameras().push_back(camera);
  scene.graph.set_camera_has_prior_focal_length({1});
  for (std::size_t image = 0; image < options.image_count; ++image) {
    const double angle =
        2.0 * (static_cast<double>(image) / static_cast<double>(options.image_count) - 0.5);
    const Eigen::Vector3d center(5.0 * std::sin(angle) + 0.2 * unit(generator),
                                 0.6 * unit(generator), -5.0 * std::cos(angle));
    const Eigen::Vector3d forward =
        (0.3 * Eigen::Vector3d(unit(generator), unit(generator), 0.0) - center).normalized();
    const Eigen::Vector3d right = Eigen::Vector3d::UnitY().cross(forward).normalized();
    const Eigen::Vector3d down = forward.cross(right);
    Eigen::Matrix3d rotation;
    rotation.row(0) = right.transpose();
    rotation.row(1) = down.transpose();
    rotation.row(2) = forward.transpose();
    scene.rotations_camera_from_world.push_back(rotation);
    scene.translations_camera_from_world.push_back(-rotation * center);
    domain::sfm::ViewGraphImage view;
    view.set_image_id(static_cast<std::uint32_t>(image + 1));
    view.set_name("frame" + std::to_string(1000 + image) + ".jpg");
    view.set_camera_index(0);
    view.keypoints().resize(scene.points.rows(), 2);
    for (Eigen::Index point = 0; point < scene.points.rows(); ++point) {
      const Eigen::Vector3d in_camera = rotation * scene.points.row(point).transpose() +
                                        scene.translations_camera_from_world[image];
      const Eigen::Vector2d normalized = in_camera.head<2>() / in_camera(2);
      const double squared_radius = normalized.squaredNorm();
      const double distortion = 1.0 + options.radial_distortion * squared_radius +
                                options.second_radial_distortion * squared_radius * squared_radius;
      const Eigen::Vector2d distorted(
          normalized(0) * distortion +
              2.0 * options.first_tangential_distortion * normalized(0) * normalized(1) +
              options.second_tangential_distortion *
                  (squared_radius + 2.0 * normalized(0) * normalized(0)),
          normalized(1) * distortion +
              options.first_tangential_distortion *
                  (squared_radius + 2.0 * normalized(1) * normalized(1)) +
              2.0 * options.second_tangential_distortion * normalized(0) * normalized(1));
      view.keypoints()(point, 0) =
          static_cast<float>(options.focal_length * distorted(0) + 0.5 * kWidth +
                             options.noise_pixels * noise(generator));
      view.keypoints()(point, 1) =
          static_cast<float>(options.focal_length * distorted(1) + 0.5 * kHeight +
                             options.noise_pixels * noise(generator));
    }
    scene.graph.images().push_back(view);
  }
  Eigen::Matrix3d calibration = Eigen::Matrix3d::Identity();
  calibration(0, 0) = options.focal_length;
  calibration(1, 1) = options.focal_length;
  calibration(0, 2) = 0.5 * kWidth;
  calibration(1, 2) = 0.5 * kHeight;
  const Eigen::Matrix3d inverse_calibration = calibration.inverse();
  for (std::size_t first = 0; first < options.image_count; ++first) {
    for (std::size_t second = first + 1; second < options.image_count; ++second) {
      const Eigen::Matrix3d rotation = scene.rotations_camera_from_world[second] *
                                       scene.rotations_camera_from_world[first].transpose();
      const Eigen::Vector3d translation = scene.translations_camera_from_world[second] -
                                          rotation * scene.translations_camera_from_world[first];
      domain::sfm::ViewGraphPair pair;
      pair.set_first_image(first);
      pair.set_second_image(second);
      pair.set_configuration(domain::sfm::TwoViewConfiguration::kUncalibrated);
      pair.set_fundamental(inverse_calibration.transpose() * SyntheticCrossMatrix(translation) *
                           rotation * inverse_calibration);
      pair.set_rotation_second_from_first(rotation);
      pair.set_translation_second_from_first(translation.normalized());
      pair.matches().resize(scene.points.rows(), 2);
      for (Eigen::Index point = 0; point < scene.points.rows(); ++point) {
        pair.matches()(point, 0) = static_cast<std::uint32_t>(point);
        pair.matches()(point, 1) = static_cast<std::uint32_t>(point);
      }
      scene.graph.pairs().push_back(pair);
    }
  }
  return scene;
}

inline domain::sfm::SfmReconstruction MakeSyntheticReconstruction(const SyntheticSfmScene& scene) {
  const std::size_t image_count = scene.graph.images().size();
  domain::sfm::SfmReconstruction reconstruction;
  reconstruction.cameras() = scene.graph.cameras();
  reconstruction.rotations_camera_from_world() = scene.rotations_camera_from_world;
  reconstruction.translations_camera_from_world().resize(static_cast<Eigen::Index>(image_count), 3);
  reconstruction.is_registered().assign(image_count, 1);
  reconstruction.image_camera_indices().assign(image_count, 0);
  for (std::size_t image = 0; image < image_count; ++image) {
    reconstruction.image_ids().push_back(scene.graph.images()[image].image_id());
    reconstruction.image_names().push_back(scene.graph.images()[image].name());
    reconstruction.translations_camera_from_world().row(static_cast<Eigen::Index>(image)) =
        scene.translations_camera_from_world[image].transpose();
  }
  reconstruction.point_positions() = scene.points;
  domain::sfm::TrackSet& tracks = reconstruction.tracks();
  tracks.positions().resize(scene.points.rows() * static_cast<Eigen::Index>(image_count), 2);
  tracks.track_offsets().push_back(0);
  for (Eigen::Index point = 0; point < scene.points.rows(); ++point) {
    for (std::size_t image = 0; image < image_count; ++image) {
      tracks.positions().row(static_cast<Eigen::Index>(tracks.image_indices().size())) =
          scene.graph.images()[image].keypoints().row(point);
      tracks.image_indices().push_back(static_cast<std::uint32_t>(image));
      tracks.feature_indices().push_back(static_cast<std::uint32_t>(point));
    }
    tracks.track_offsets().push_back(static_cast<std::uint32_t>(tracks.image_indices().size()));
  }
  return reconstruction;
}

inline double RotationAngle(const Eigen::Matrix3d& rotation) {
  return Eigen::AngleAxisd(rotation).angle();
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_SYNTHETIC_SFM_SCENE_H_

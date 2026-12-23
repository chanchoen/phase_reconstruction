#include "core/geometry/registration/sparse_world_up_aligner.h"

#include "core/geometry/transform/rotation_converter.h"

namespace phase::core::geometry {

std::optional<CameraUpRotation> SparseWorldUpAligner::Run(
    std::vector<domain::frame::OptimizationView>* views, domain::frame::SparseModel* model) {
  std::vector<Eigen::Matrix3d> rotations;
  rotations.reserve(views->size());
  for (const auto& view : *views) {
    rotations.push_back(view.camera().rotation_camera_from_world().cast<double>());
  }
  const std::optional<CameraUpRotation> up = CameraUpRotationCalculator::Run(rotations);
  if (!up.has_value()) {
    return std::nullopt;
  }
  const Eigen::Matrix3d world_from_aligned = up->aligned_from_solved().transpose();
  const Eigen::Matrix3f world_from_aligned_f = world_from_aligned.cast<float>();
  for (auto& view : *views) {
    view.camera().rotation_camera_from_world() =
        view.camera().rotation_camera_from_world() * world_from_aligned_f;
  }
  if (model != nullptr) {
    for (auto& image : model->images()) {
      TurnImage(world_from_aligned, &image);
    }
    for (auto& image : model->skipped_images()) {
      TurnImage(world_from_aligned, &image);
    }
    Eigen::MatrixXf& point_positions = model->point_positions();
    if (point_positions.rows() > 0) {
      point_positions = point_positions * world_from_aligned_f;
    }
  }
  return up;
}

void SparseWorldUpAligner::TurnImage(const Eigen::Matrix3d& world_from_aligned,
                                     domain::frame::SparseImage* image) {
  image->set_quaternion_camera_from_world(RotationConverter::ToQuaternion(Eigen::Matrix3d(
      RotationConverter::ToMatrix(image->quaternion_camera_from_world()) * world_from_aligned)));
}

}  // namespace phase::core::geometry

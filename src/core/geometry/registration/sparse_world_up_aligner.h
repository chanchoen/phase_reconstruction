#ifndef CORE_GEOMETRY_REGISTRATION_SPARSE_WORLD_UP_ALIGNER_H_
#define CORE_GEOMETRY_REGISTRATION_SPARSE_WORLD_UP_ALIGNER_H_

#include <optional>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/registration/camera_up_rotation_calculator.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::geometry {

class SparseWorldUpAligner {
 public:
  static std::optional<CameraUpRotation> Run(std::vector<domain::frame::OptimizationView>* views,
                                             domain::frame::SparseModel* model);

 private:
  static void TurnImage(const Eigen::Matrix3d& world_from_aligned,
                        domain::frame::SparseImage* image);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_REGISTRATION_SPARSE_WORLD_UP_ALIGNER_H_

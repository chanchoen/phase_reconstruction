#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_OBSERVATION_RAY_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_OBSERVATION_RAY_CALCULATOR_H_

#include <cstddef>
#include <optional>
#include <vector>

#include "domain/sfm/sfm_reconstruction.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class ObservationRayCalculator {
 public:
  static std::optional<Eigen::Matrix<double, Eigen::Dynamic, 2>> Run(
      const domain::sfm::SfmReconstruction& reconstruction);

 private:
  static std::vector<Eigen::Index> CollectCameraObservations(
      const domain::sfm::SfmReconstruction& reconstruction, std::size_t camera);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_OBSERVATION_RAY_CALCULATOR_H_

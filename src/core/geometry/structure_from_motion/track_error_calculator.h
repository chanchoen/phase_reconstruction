#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TRACK_ERROR_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TRACK_ERROR_CALCULATOR_H_

#include <cstddef>
#include <optional>

#include "domain/sfm/sfm_reconstruction.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class TrackErrorCalculator {
 public:
  static std::optional<Eigen::VectorXd> Run(const domain::sfm::SfmReconstruction& reconstruction);

 private:
  using Rays = Eigen::Matrix<double, Eigen::Dynamic, 2>;

  static double CalculateMeanPixelError(const domain::sfm::SfmReconstruction& reconstruction,
                                        const Rays& rays, std::size_t track);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TRACK_ERROR_CALCULATOR_H_

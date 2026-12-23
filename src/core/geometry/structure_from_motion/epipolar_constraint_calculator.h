#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_EPIPOLAR_CONSTRAINT_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_EPIPOLAR_CONSTRAINT_CALCULATOR_H_

#include "core/geometry/structure_from_motion/normal_matrix_null_vector_calculator.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class EpipolarConstraintCalculator {
 public:
  static NormalMatrixNullVectorCalculator::Values Run(const Eigen::Vector2d& first_point,
                                                      const Eigen::Vector2d& second_point);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_EPIPOLAR_CONSTRAINT_CALCULATOR_H_

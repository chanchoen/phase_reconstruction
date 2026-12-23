#include "core/geometry/structure_from_motion/epipolar_constraint_calculator.h"

namespace phase::core::geometry {

NormalMatrixNullVectorCalculator::Values EpipolarConstraintCalculator::Run(
    const Eigen::Vector2d& first_point, const Eigen::Vector2d& second_point) {
  const double first_x = first_point(0);
  const double first_y = first_point(1);
  const double second_x = second_point(0);
  const double second_y = second_point(1);
  NormalMatrixNullVectorCalculator::Values constraint;
  constraint << second_x * first_x, second_x * first_y, second_x, second_y * first_x,
      second_y * first_y, second_y, first_x, first_y, 1.0;
  return constraint;
}

}  // namespace phase::core::geometry

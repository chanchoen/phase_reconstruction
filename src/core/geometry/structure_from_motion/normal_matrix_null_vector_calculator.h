#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_NORMAL_MATRIX_NULL_VECTOR_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_NORMAL_MATRIX_NULL_VECTOR_CALCULATOR_H_

#include <optional>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class NormalMatrixNullVectorCalculator {
 public:
  static constexpr Eigen::Index kValueCount_ = 9;

  using NormalMatrix = Eigen::Matrix<double, kValueCount_, kValueCount_>;
  using Values = Eigen::Matrix<double, kValueCount_, 1>;
  using MatrixOfValues = Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>;

  static std::optional<Eigen::Matrix3d> Run(const NormalMatrix& normal);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_NORMAL_MATRIX_NULL_VECTOR_CALCULATOR_H_

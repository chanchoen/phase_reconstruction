#include "core/geometry/structure_from_motion/normal_matrix_null_vector_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::Matrix3d> NormalMatrixNullVectorCalculator::Run(const NormalMatrix& normal) {
  const Eigen::SelfAdjointEigenSolver<NormalMatrix> solver(normal.selfadjointView<Eigen::Lower>());
  if (solver.info() != Eigen::Success) {
    return std::nullopt;
  }
  return Eigen::Matrix3d(MatrixOfValues(solver.eigenvectors().col(0).data()));
}

}  // namespace phase::core::geometry

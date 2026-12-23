#include "core/geometry/structure_from_motion/essential_matrix_calculator_with_five_points.h"

#include <cmath>
#include <complex>

#include "core/geometry/structure_from_motion/epipolar_constraint_calculator.h"

namespace phase::core::geometry {

std::vector<Eigen::Matrix3d> EssentialMatrixCalculatorWithFivePoints::Run(
    const Points& first_points, const Points& second_points) {
  const Basis basis = CalculateNullSpace(first_points, second_points);
  const std::optional<ActionMatrix> action = CalculateActionMatrix(CalculateConstraints(basis));
  if (!action) {
    return {};
  }
  return CalculateSolutions(*action, basis);
}

EssentialMatrixCalculatorWithFivePoints::Basis
EssentialMatrixCalculatorWithFivePoints::CalculateNullSpace(const Points& first_points,
                                                            const Points& second_points) {
  Eigen::Matrix<double, kPointCount_, NormalMatrixNullVectorCalculator::kValueCount_> epipolar;
  for (Eigen::Index point = 0; point < kPointCount_; ++point) {
    epipolar.row(point) = EpipolarConstraintCalculator::Run(first_points.row(point).transpose(),
                                                            second_points.row(point).transpose())
                              .transpose();
  }
  const Eigen::JacobiSVD<
      Eigen::Matrix<double, kPointCount_, NormalMatrixNullVectorCalculator::kValueCount_>>
      svd(epipolar, Eigen::ComputeFullV);
  const NormalMatrixNullVectorCalculator::NormalMatrix& right = svd.matrixV();
  Basis basis;
  for (Eigen::Index member = 0; member < kBasisCount_; ++member) {
    basis[static_cast<std::size_t>(member)] = NormalMatrixNullVectorCalculator::MatrixOfValues(
        right.col(NormalMatrixNullVectorCalculator::kValueCount_ - kBasisCount_ + member).data());
  }
  return basis;
}

EssentialMatrixCalculatorWithFivePoints::Constraints
EssentialMatrixCalculatorWithFivePoints::CalculateConstraints(const Basis& basis) {
  Linear entries[3][3];
  for (Eigen::Index row = 0; row < 3; ++row) {
    for (Eigen::Index column = 0; column < 3; ++column) {
      entries[row][column] = CalculateEntryPolynomial(basis, row, column);
    }
  }
  Quadratic gram[3][3];
  Quadratic trace = Quadratic::Zero();
  for (Eigen::Index row = 0; row < 3; ++row) {
    for (Eigen::Index column = 0; column < 3; ++column) {
      gram[row][column] = Multiply(entries[row][0], entries[column][0]) +
                          Multiply(entries[row][1], entries[column][1]) +
                          Multiply(entries[row][2], entries[column][2]);
    }
    trace += gram[row][row];
  }
  for (Eigen::Index diagonal = 0; diagonal < 3; ++diagonal) {
    gram[diagonal][diagonal] -= 0.5 * trace;
  }
  Constraints constraints;
  for (Eigen::Index row = 0; row < 3; ++row) {
    for (Eigen::Index column = 0; column < 3; ++column) {
      constraints.row(3 * row + column) =
          (Multiply(gram[row][0], entries[0][column]) + Multiply(gram[row][1], entries[1][column]) +
           Multiply(gram[row][2], entries[2][column]))
              .transpose();
    }
  }
  const Quadratic minor0 =
      Multiply(entries[1][1], entries[2][2]) - Multiply(entries[1][2], entries[2][1]);
  const Quadratic minor1 =
      Multiply(entries[1][0], entries[2][2]) - Multiply(entries[1][2], entries[2][0]);
  const Quadratic minor2 =
      Multiply(entries[1][0], entries[2][1]) - Multiply(entries[1][1], entries[2][0]);
  constraints.row(kConstraintCount_ - 1) =
      (Multiply(minor0, entries[0][0]) - Multiply(minor1, entries[0][1]) +
       Multiply(minor2, entries[0][2]))
          .transpose();
  return constraints;
}

EssentialMatrixCalculatorWithFivePoints::Linear
EssentialMatrixCalculatorWithFivePoints::CalculateEntryPolynomial(const Basis& basis,
                                                                  Eigen::Index row,
                                                                  Eigen::Index column) {
  return Linear(basis[0](row, column), basis[1](row, column), basis[2](row, column),
                basis[3](row, column));
}

EssentialMatrixCalculatorWithFivePoints::Quadratic
EssentialMatrixCalculatorWithFivePoints::Multiply(const Linear& first, const Linear& second) {
  Quadratic product;
  product << first(0) * second(0), first(0) * second(1) + first(1) * second(0),
      first(0) * second(2) + first(2) * second(0), first(1) * second(1),
      first(1) * second(2) + first(2) * second(1), first(2) * second(2),
      first(0) * second(3) + first(3) * second(0), first(1) * second(3) + first(3) * second(1),
      first(2) * second(3) + first(3) * second(2), first(3) * second(3);
  return product;
}

EssentialMatrixCalculatorWithFivePoints::Cubic EssentialMatrixCalculatorWithFivePoints::Multiply(
    const Quadratic& quadratic, const Linear& linear) {
  Cubic product;
  product << quadratic(0) * linear(0), quadratic(0) * linear(1) + quadratic(1) * linear(0),
      quadratic(0) * linear(2) + quadratic(2) * linear(0),
      quadratic(1) * linear(1) + quadratic(3) * linear(0),
      quadratic(1) * linear(2) + quadratic(2) * linear(1) + quadratic(4) * linear(0),
      quadratic(2) * linear(2) + quadratic(5) * linear(0), quadratic(3) * linear(1),
      quadratic(3) * linear(2) + quadratic(4) * linear(1),
      quadratic(4) * linear(2) + quadratic(5) * linear(1), quadratic(5) * linear(2),
      quadratic(0) * linear(3) + quadratic(6) * linear(0),
      quadratic(1) * linear(3) + quadratic(6) * linear(1) + quadratic(7) * linear(0),
      quadratic(2) * linear(3) + quadratic(6) * linear(2) + quadratic(8) * linear(0),
      quadratic(3) * linear(3) + quadratic(7) * linear(1),
      quadratic(4) * linear(3) + quadratic(7) * linear(2) + quadratic(8) * linear(1),
      quadratic(5) * linear(3) + quadratic(8) * linear(2),
      quadratic(6) * linear(3) + quadratic(9) * linear(0),
      quadratic(7) * linear(3) + quadratic(9) * linear(1),
      quadratic(8) * linear(3) + quadratic(9) * linear(2), quadratic(9) * linear(3);
  return product;
}

std::optional<EssentialMatrixCalculatorWithFivePoints::ActionMatrix>
EssentialMatrixCalculatorWithFivePoints::CalculateActionMatrix(const Constraints& constraints) {
  const Eigen::FullPivLU<ActionMatrix> cubic_terms(constraints.leftCols<kConstraintCount_>());
  if (!cubic_terms.isInvertible()) {
    return std::nullopt;
  }
  const ActionMatrix reduced = cubic_terms.solve(constraints.rightCols<kConstraintCount_>());
  if (!reduced.allFinite()) {
    return std::nullopt;
  }
  ActionMatrix action = ActionMatrix::Zero();
  action.topRows<kXTerm_>() = -reduced.topRows<kXTerm_>();
  action(kXTerm_, kXSquaredTerm_) = 1.0;
  action(kYTerm_, kXyTerm_) = 1.0;
  action(kZTerm_, kXzTerm_) = 1.0;
  action(kUnitTerm_, kXTerm_) = 1.0;
  return action;
}

std::vector<Eigen::Matrix3d> EssentialMatrixCalculatorWithFivePoints::CalculateSolutions(
    const ActionMatrix& action, const Basis& basis) {
  const Eigen::EigenSolver<ActionMatrix> solver(action);
  std::vector<Eigen::Matrix3d> solutions;
  if (solver.info() != Eigen::Success) {
    return solutions;
  }
  for (Eigen::Index index = 0; index < kConstraintCount_; ++index) {
    const std::complex<double> scale = solver.eigenvectors()(kUnitTerm_, index);
    if (std::abs(solver.eigenvalues()(index).imag()) > kMaxImaginaryPart_ ||
        std::abs(scale) < kMinHomogeneousScale_) {
      continue;
    }
    const double x = (solver.eigenvectors()(kXTerm_, index) / scale).real();
    const double y = (solver.eigenvectors()(kYTerm_, index) / scale).real();
    const double z = (solver.eigenvectors()(kZTerm_, index) / scale).real();
    const Eigen::Matrix3d essential = x * basis[0] + y * basis[1] + z * basis[2] + basis[3];
    if (essential.allFinite()) {
      solutions.push_back(essential / essential.norm());
    }
  }
  return solutions;
}

}  // namespace phase::core::geometry

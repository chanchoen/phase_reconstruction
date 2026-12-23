#include "core/geometry/image/sharpness_calculator_with_laplacian.h"

namespace phase::core::geometry {

std::optional<float> SharpnessCalculatorWithLaplacian::Run(const Eigen::MatrixXf& gray) {
  if (!gray.allFinite()) {
    return std::nullopt;
  }
  if (gray.rows() < 3 || gray.cols() < 3) {
    return 0.0f;
  }
  const double count = static_cast<double>(gray.rows() - 2) * static_cast<double>(gray.cols() - 2);
  double sum = 0.0;
  for (Eigen::Index row = 1; row + 1 < gray.rows(); ++row) {
    for (Eigen::Index column = 1; column + 1 < gray.cols(); ++column) {
      sum += LaplacianAt(gray, row, column);
    }
  }
  const double mean = sum / count;
  double squared_deviation_sum = 0.0;
  for (Eigen::Index row = 1; row + 1 < gray.rows(); ++row) {
    for (Eigen::Index column = 1; column + 1 < gray.cols(); ++column) {
      const double deviation = LaplacianAt(gray, row, column) - mean;
      squared_deviation_sum += deviation * deviation;
    }
  }
  return static_cast<float>(squared_deviation_sum / count);
}

double SharpnessCalculatorWithLaplacian::LaplacianAt(const Eigen::MatrixXf& gray, Eigen::Index row,
                                                     Eigen::Index column) {
  return static_cast<double>(gray(row - 1, column)) + static_cast<double>(gray(row + 1, column)) +
         static_cast<double>(gray(row, column - 1)) + static_cast<double>(gray(row, column + 1)) -
         4.0 * static_cast<double>(gray(row, column));
}

}  // namespace phase::core::geometry

#include "core/geometry/image/image_downsample_calculator_with_area_average.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <vector>

#include "core/geometry/image/area_average_weight_calculator.h"

namespace phase::core::geometry {

std::shared_ptr<Eigen::MatrixXf> ImageDownsampleCalculatorWithAreaAverage::Run(
    const Eigen::MatrixXf& image, int max_long_side) {
  if (max_long_side < 1 || image.size() == 0) {
    return nullptr;
  }
  const Eigen::Index long_side = std::max(image.rows(), image.cols());
  if (long_side <= max_long_side) {
    return std::make_shared<Eigen::MatrixXf>(image);
  }
  const auto [target_rows, target_columns] =
      CalculateSize(image.rows(), image.cols(), max_long_side);

  const std::vector<std::vector<AreaAverageWeight>> row_weights =
      AreaAverageWeightCalculator::Run(image.rows(), target_rows);
  const std::vector<std::vector<AreaAverageWeight>> column_weights =
      AreaAverageWeightCalculator::Run(image.cols(), target_columns);

  Eigen::MatrixXf row_reduced = Eigen::MatrixXf::Zero(target_rows, image.cols());
  for (Eigen::Index target_row = 0; target_row < target_rows; ++target_row) {
    for (const auto& entry : row_weights[static_cast<std::size_t>(target_row)]) {
      row_reduced.row(target_row) += entry.weight() * image.row(entry.source());
    }
  }
  std::shared_ptr<Eigen::MatrixXf> result =
      std::make_shared<Eigen::MatrixXf>(Eigen::MatrixXf::Zero(target_rows, target_columns));
  for (Eigen::Index target_column = 0; target_column < target_columns; ++target_column) {
    for (const auto& entry : column_weights[static_cast<std::size_t>(target_column)]) {
      result->col(target_column) += entry.weight() * row_reduced.col(entry.source());
    }
  }
  return result;
}

std::pair<Eigen::Index, Eigen::Index> ImageDownsampleCalculatorWithAreaAverage::CalculateSize(
    Eigen::Index rows, Eigen::Index cols, int max_long_side) {
  const Eigen::Index long_side = std::max(rows, cols);
  if (max_long_side < 1 || long_side <= max_long_side) {
    return {rows, cols};
  }
  const double scale = static_cast<double>(max_long_side) / static_cast<double>(long_side);
  return {std::max<Eigen::Index>(
              1, static_cast<Eigen::Index>(std::lround(static_cast<double>(rows) * scale))),
          std::max<Eigen::Index>(
              1, static_cast<Eigen::Index>(std::lround(static_cast<double>(cols) * scale)))};
}

}  // namespace phase::core::geometry

#include "core/geometry/image/dssim_window_calculator.h"

#include <cmath>
#include <cstddef>

namespace phase::core::geometry {

std::optional<domain::frame::DssimWindow> DssimWindowCalculator::Run(Eigen::Index rows,
                                                                     Eigen::Index cols) {
  if (rows <= 0 || cols <= 0) {
    return std::nullopt;
  }
  domain::frame::DssimWindow window;
  std::array<double, domain::frame::DssimWindow::kSize_>& weights = window.weights();
  double total = 0.0;
  for (int offset = -domain::frame::DssimWindow::kRadius_;
       offset <= domain::frame::DssimWindow::kRadius_; ++offset) {
    const double distance = static_cast<double>(offset);
    const double weight = std::exp(-distance * distance / (2.0 * kSigma_ * kSigma_));
    weights[static_cast<std::size_t>(offset + domain::frame::DssimWindow::kRadius_)] = weight;
    total += weight;
  }
  for (auto& weight : weights) {
    weight /= total;
  }
  window.row_mass() = Mass(rows, weights);
  window.column_mass() = Mass(cols, weights);
  return window;
}

std::vector<double> DssimWindowCalculator::Mass(
    Eigen::Index length, const std::array<double, domain::frame::DssimWindow::kSize_>& weights) {
  std::vector<double> mass(static_cast<std::size_t>(length), 0.0);
  for (Eigen::Index index = 0; index < length; ++index) {
    for (int offset = -domain::frame::DssimWindow::kRadius_;
         offset <= domain::frame::DssimWindow::kRadius_; ++offset) {
      const Eigen::Index source = index + offset;
      if (source >= 0 && source < length) {
        mass[static_cast<std::size_t>(index)] +=
            weights[static_cast<std::size_t>(offset + domain::frame::DssimWindow::kRadius_)];
      }
    }
  }
  return mass;
}

}  // namespace phase::core::geometry

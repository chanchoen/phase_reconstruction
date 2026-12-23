#include "core/geometry/image/dssim_window_mass_calculator.h"

#include <cstddef>

namespace phase::core::geometry {

std::vector<float> DssimWindowMassCalculator::Run(const domain::frame::DssimWindow& window) {
  const std::vector<double>& row_mass = window.row_mass();
  const std::vector<double>& column_masses = window.column_mass();
  const std::size_t rows = row_mass.size();
  const std::size_t cols = column_masses.size();
  std::vector<float> mass(rows * cols);
  for (std::size_t col = 0; col < cols; ++col) {
    const double column_mass = column_masses[col];
    for (std::size_t row = 0; row < rows; ++row) {
      mass[col * rows + row] = static_cast<float>(row_mass[row] * column_mass);
    }
  }
  return mass;
}

}  // namespace phase::core::geometry

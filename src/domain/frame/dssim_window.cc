#include "domain/frame/dssim_window.h"

namespace phase::domain::frame {

bool DssimWindow::IsValid() const {
  for (const auto& weight : weights_) {
    if (!(weight >= 0.0)) {
      return false;
    }
  }
  return true;
}

const std::array<double, DssimWindow::kSize_>& DssimWindow::weights() const {
  return weights_;
}

std::array<double, DssimWindow::kSize_>& DssimWindow::weights() {
  return weights_;
}

void DssimWindow::set_weights(const std::array<double, kSize_>& weights) {
  weights_ = weights;
}

const std::vector<double>& DssimWindow::row_mass() const {
  return row_mass_;
}

std::vector<double>& DssimWindow::row_mass() {
  return row_mass_;
}

void DssimWindow::set_row_mass(const std::vector<double>& row_mass) {
  row_mass_ = row_mass;
}

const std::vector<double>& DssimWindow::column_mass() const {
  return column_mass_;
}

std::vector<double>& DssimWindow::column_mass() {
  return column_mass_;
}

void DssimWindow::set_column_mass(const std::vector<double>& column_mass) {
  column_mass_ = column_mass;
}

}  // namespace phase::domain::frame

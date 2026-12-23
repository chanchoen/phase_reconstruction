#ifndef CORE_GEOMETRY_IMAGE_DSSIM_WINDOW_CALCULATOR_H_
#define CORE_GEOMETRY_IMAGE_DSSIM_WINDOW_CALCULATOR_H_

#include <array>
#include <optional>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/dssim_window.h"

namespace phase::core::geometry {

class DssimWindowCalculator {
 public:
  static std::optional<domain::frame::DssimWindow> Run(Eigen::Index rows, Eigen::Index cols);

 private:
  static std::vector<double> Mass(
      Eigen::Index length, const std::array<double, domain::frame::DssimWindow::kSize_>& weights);

  static constexpr double kSigma_ = 1.5;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_DSSIM_WINDOW_CALCULATOR_H_

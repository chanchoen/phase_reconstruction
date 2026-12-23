#ifndef CORE_GEOMETRY_IMAGE_DSSIM_WINDOW_MASS_CALCULATOR_H_
#define CORE_GEOMETRY_IMAGE_DSSIM_WINDOW_MASS_CALCULATOR_H_

#include <vector>

#include "domain/frame/dssim_window.h"

namespace phase::core::geometry {

class DssimWindowMassCalculator {
 public:
  static std::vector<float> Run(const domain::frame::DssimWindow& window);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_DSSIM_WINDOW_MASS_CALCULATOR_H_

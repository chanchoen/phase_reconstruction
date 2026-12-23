#include "core/geometry/image/dssim_window_mass_calculator.h"

#include <gtest/gtest.h>

#include <vector>

namespace phase::core::geometry {

TEST(DssimWindowMassCalculatorTest, IsTheColumnMajorOuterProductOfRowAndColumnMass) {
  domain::frame::DssimWindow window;
  window.set_row_mass({0.5, 1.0});
  window.set_column_mass({0.25, 1.0, 2.0});
  const std::vector<float> mass = DssimWindowMassCalculator::Run(window);
  EXPECT_EQ(mass, (std::vector<float>{0.125f, 0.25f, 0.5f, 1.0f, 1.0f, 2.0f}));
}

}  // namespace phase::core::geometry

#include "domain/frame/dssim_window.h"

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <vector>

namespace phase::domain::frame {

TEST(DssimWindowTest, StartsWithZeroWeightsAndNoMasses) {
  const DssimWindow window;
  EXPECT_EQ(DssimWindow::kSize_, 2 * DssimWindow::kRadius_ + 1);
  for (const double weight : window.weights()) {
    EXPECT_DOUBLE_EQ(weight, 0.0);
  }
  EXPECT_TRUE(window.row_mass().empty());
  EXPECT_TRUE(window.column_mass().empty());
  EXPECT_TRUE(window.IsValid());
}

TEST(DssimWindowTest, KeepsTheFieldsItIsGiven) {
  std::array<double, DssimWindow::kSize_> weights{};
  weights[DssimWindow::kRadius_] = 1.0;
  DssimWindow window;
  window.set_weights(weights);
  window.set_row_mass({0.5, 1.0});
  window.set_column_mass({0.25});
  EXPECT_EQ(window.weights(), weights);
  EXPECT_EQ(window.row_mass(), (std::vector<double>{0.5, 1.0}));
  EXPECT_EQ(window.column_mass(), (std::vector<double>{0.25}));
}

TEST(DssimWindowTest, RejectsNegativeOrNotANumberWeights) {
  DssimWindow window;
  window.weights()[0] = -0.1;
  EXPECT_FALSE(window.IsValid());
  window.weights()[0] = std::numeric_limits<double>::quiet_NaN();
  EXPECT_FALSE(window.IsValid());
  window.weights()[0] = 0.1;
  EXPECT_TRUE(window.IsValid());
}

}  // namespace phase::domain::frame

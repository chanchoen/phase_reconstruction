#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_DSSIM_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_DSSIM_H_

#include <memory>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/rendered_image.h"
#include "test_support/cpu_reference/loss_calculator_with_l1.h"

namespace phase::core::geometry {

class LossCalculatorWithDssim {
 public:
  static std::shared_ptr<domain::frame::ImageLoss> Run(const domain::frame::RenderedImage& rendered,
                                                       const domain::frame::RenderedImage& target);

 private:
  static constexpr int kWindowRadius_ = 5;
  static constexpr double kWindowSigma_ = 1.5;
  static constexpr double kC1_ = 0.01 * 0.01;
  static constexpr double kC2_ = 0.03 * 0.03;

  static double AccumulateChannel(const Eigen::MatrixXf& rendered, const Eigen::MatrixXf& target,
                                  double loss_gradient_per_ssim, Eigen::MatrixXf* gradient);

  static Eigen::MatrixXd Convolve(const Eigen::MatrixXd& image);
  static Eigen::VectorXd WindowWeights();
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_DSSIM_H_

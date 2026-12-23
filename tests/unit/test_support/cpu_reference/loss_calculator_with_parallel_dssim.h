#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_PARALLEL_DSSIM_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_PARALLEL_DSSIM_H_

#include <array>
#include <memory>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/image/dssim_window_calculator.h"
#include "domain/frame/rendered_image.h"
#include "test_support/cpu_reference/loss_calculator_with_l1.h"

namespace phase::core::geometry {

class LossCalculatorWithParallelDssim {
 public:
  static std::shared_ptr<domain::frame::ImageLoss> Run(const domain::frame::RenderedImage& rendered,
                                                       const domain::frame::RenderedImage& target,
                                                       int thread_count = 0);

 private:
  using Pass = void (LossCalculatorWithParallelDssim::*)(Eigen::Index, Eigen::Index, float*);

  static constexpr int kWindowRadius_ = domain::frame::DssimWindow::kRadius_;
  static constexpr int kWindowSize_ = domain::frame::DssimWindow::kSize_;
  static constexpr float kC1_ = static_cast<float>(0.01 * 0.01);
  static constexpr float kC2_ = static_cast<float>(0.03 * 0.03);
  static constexpr int kMomentCount_ = 5;
  static constexpr int kTermCount_ = 3;
  static constexpr int kMaximumThreadCount_ = 8;
  static constexpr Eigen::Index kMinimumColumnsPerThread_ = 16;

  LossCalculatorWithParallelDssim(const domain::frame::RenderedImage& rendered,
                                  const domain::frame::RenderedImage& target, int thread_count,
                                  domain::frame::DssimWindow window);

  void RunPass(Pass pass);
  void ConvolveMomentsVertically(Eigen::Index begin, Eigen::Index end, float* scratch);
  void EvaluateSsimTerms(Eigen::Index begin, Eigen::Index end, float* scratch);
  void ConvolveTermsVertically(Eigen::Index begin, Eigen::Index end, float* scratch);
  void EvaluateGradient(Eigen::Index begin, Eigen::Index end, float* scratch);

  float* MomentPlane(int channel, int moment, Eigen::Index col);
  float* TermPlane(std::vector<float>* planes, int channel, int term, Eigen::Index col);

  Eigen::Index rows_ = 0;
  Eigen::Index cols_ = 0;
  int thread_count_ = 1;
  float loss_gradient_per_ssim_ = 0.0f;
  std::array<const float*, 3> rendered_{};
  std::array<const float*, 3> target_{};
  std::array<float*, 3> gradient_{};
  std::array<float, kWindowSize_> weights_{};
  domain::frame::DssimWindow window_;
  std::vector<float> moments_;
  std::vector<float> terms_;
  std::vector<float> smoothed_terms_;
  std::vector<float> scratch_;
  std::vector<double> column_ssim_sums_;
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_PARALLEL_DSSIM_H_

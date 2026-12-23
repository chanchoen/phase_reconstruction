#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_PHOTOMETRIC_LOSS_CALCULATOR_WITH_CPU_REFERENCE_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_PHOTOMETRIC_LOSS_CALCULATOR_WITH_CPU_REFERENCE_H_

#include <string>

#include "wrapped_external/eigen_dense_include.h"

#include "core/ports/reconstruction/photometric_loss_calculator.h"
#include "domain/frame/photometric_loss.h"
#include "domain/frame/rendered_image.h"

namespace phase::infrastructure::rendering {
class PhotometricLossCalculatorWithCpuReference final
    : public core::ports::PhotometricLossCalculator {
 public:
  std::string backend_name() const override { return "cpu"; }

  domain::frame::PhotometricLoss Run(const domain::frame::RenderedImage& rendered,
                                     const domain::frame::RenderedImage& target) override;

  static domain::frame::PhotometricLoss Calculate(const domain::frame::RenderedImage& rendered,
                                                  const domain::frame::RenderedImage& target);
  static domain::frame::PhotometricLoss Calculate(const domain::frame::RenderedImage& rendered,
                                                  const domain::frame::RenderedImage& target,
                                                  const Eigen::MatrixXf& weight);

 private:
  static domain::frame::RenderedImage Weighted(const domain::frame::RenderedImage& image,
                                               const Eigen::MatrixXf& weight);
};

}  // namespace phase::infrastructure::rendering

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_PHOTOMETRIC_LOSS_CALCULATOR_WITH_CPU_REFERENCE_H_

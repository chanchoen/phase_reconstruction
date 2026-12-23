#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_L1_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_L1_H_

#include <memory>

#include "domain/frame/image_loss.h"
#include "domain/frame/rendered_image.h"

namespace phase::core::geometry {

class LossCalculatorWithL1 {
 public:
  static std::shared_ptr<domain::frame::ImageLoss> Run(const domain::frame::RenderedImage& rendered,
                                                       const domain::frame::RenderedImage& target);

 private:
  static double AccumulateChannel(const Eigen::MatrixXf& rendered, const Eigen::MatrixXf& target,
                                  float gradient_scale, Eigen::MatrixXf* gradient);
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_L1_H_

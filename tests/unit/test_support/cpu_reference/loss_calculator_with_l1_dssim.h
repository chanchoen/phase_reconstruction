#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_L1_DSSIM_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_L1_DSSIM_H_

#include <memory>

#include "domain/frame/photometric_loss.h"
#include "domain/frame/rendered_image.h"

namespace phase::core::geometry {

class LossCalculatorWithL1Dssim {
 public:
  static std::shared_ptr<domain::frame::PhotometricLoss> Run(
      const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target,
      float dssim_weight);
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_LOSS_CALCULATOR_WITH_L1_DSSIM_H_

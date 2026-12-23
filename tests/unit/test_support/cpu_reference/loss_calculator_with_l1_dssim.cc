#include "test_support/cpu_reference/loss_calculator_with_l1_dssim.h"

#include <utility>

#include "test_support/cpu_reference/loss_calculator_with_l1.h"
#include "test_support/cpu_reference/loss_calculator_with_parallel_dssim.h"

namespace phase::core::geometry {

std::shared_ptr<domain::frame::PhotometricLoss> LossCalculatorWithL1Dssim::Run(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target,
    float dssim_weight) {
  if (!(dssim_weight >= 0.0f && dssim_weight <= 1.0f)) {
    return nullptr;
  }
  const std::shared_ptr<domain::frame::ImageLoss> l1_loss =
      LossCalculatorWithL1::Run(rendered, target);
  if (l1_loss == nullptr) {
    return nullptr;
  }
  std::shared_ptr<domain::frame::PhotometricLoss> loss =
      std::make_shared<domain::frame::PhotometricLoss>();
  loss->set_l1_value(l1_loss->value());
  if (dssim_weight == 0.0f) {
    loss->set_value(l1_loss->value());
    loss->gradient() = std::move(l1_loss->gradient());
    return loss;
  }

  const std::shared_ptr<domain::frame::ImageLoss> dssim_loss =
      LossCalculatorWithParallelDssim::Run(rendered, target);
  if (dssim_loss == nullptr) {
    return nullptr;
  }
  const double weight = static_cast<double>(dssim_weight);
  const float l1_scale = 1.0f - dssim_weight;
  loss->set_dssim_value(dssim_loss->value());
  loss->set_value((1.0 - weight) * l1_loss->value() + weight * dssim_loss->value());
  loss->gradient().red() =
      l1_scale * l1_loss->gradient().red() + dssim_weight * dssim_loss->gradient().red();
  loss->gradient().green() =
      l1_scale * l1_loss->gradient().green() + dssim_weight * dssim_loss->gradient().green();
  loss->gradient().blue() =
      l1_scale * l1_loss->gradient().blue() + dssim_weight * dssim_loss->gradient().blue();
  return loss;
}

}  // namespace phase::core::geometry

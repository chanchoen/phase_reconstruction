#include "test_support/cpu_reference/photometric_loss_calculator_with_cpu_reference.h"

#include <memory>
#include <stdexcept>

#include "infrastructure/splat/training/photometric_loss_calculator_with_vulkan.h"
#include "test_support/cpu_reference/loss_calculator_with_l1_dssim.h"

namespace phase::infrastructure::rendering {

domain::frame::PhotometricLoss PhotometricLossCalculatorWithCpuReference::Run(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target) {
  return Calculate(rendered, target);
}

domain::frame::PhotometricLoss PhotometricLossCalculatorWithCpuReference::Calculate(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target) {
  const std::shared_ptr<domain::frame::PhotometricLoss> l1_dssim =
      core::geometry::LossCalculatorWithL1Dssim::Run(
          rendered, target, splat::PhotometricLossCalculatorWithVulkan::kDssimWeight_);
  if (l1_dssim == nullptr) {
    throw std::invalid_argument("Rendered and target images must be non-empty and equal in size.");
  }
  domain::frame::PhotometricLoss loss = *l1_dssim;
  const double count = 3.0 * static_cast<double>(rendered.red().size());
  const float scale =
      static_cast<float>(2.0 * splat::PhotometricLossCalculatorWithVulkan::kL2Weight_ / count);
  const double squared = static_cast<double>((rendered.red() - target.red()).squaredNorm()) +
                         static_cast<double>((rendered.green() - target.green()).squaredNorm()) +
                         static_cast<double>((rendered.blue() - target.blue()).squaredNorm());
  loss.set_mean_squared_error(squared / count);
  loss.set_value(loss.value() +
                 static_cast<double>(splat::PhotometricLossCalculatorWithVulkan::kL2Weight_) *
                     loss.mean_squared_error());
  loss.gradient().red() += scale * (rendered.red() - target.red());
  loss.gradient().green() += scale * (rendered.green() - target.green());
  loss.gradient().blue() += scale * (rendered.blue() - target.blue());
  return loss;
}

domain::frame::PhotometricLoss PhotometricLossCalculatorWithCpuReference::Calculate(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target,
    const Eigen::MatrixXf& weight) {
  if (weight.rows() != rendered.red().rows() || weight.cols() != rendered.red().cols()) {
    throw std::invalid_argument("The loss weight must have the size of the rendered image.");
  }
  domain::frame::PhotometricLoss loss =
      Calculate(Weighted(rendered, weight), Weighted(target, weight));
  loss.gradient() = Weighted(loss.gradient(), weight);
  return loss;
}

domain::frame::RenderedImage PhotometricLossCalculatorWithCpuReference::Weighted(
    const domain::frame::RenderedImage& image, const Eigen::MatrixXf& weight) {
  domain::frame::RenderedImage weighted;
  weighted.red() = image.red().cwiseProduct(weight);
  weighted.green() = image.green().cwiseProduct(weight);
  weighted.blue() = image.blue().cwiseProduct(weight);
  weighted.set_alpha(image.alpha());
  return weighted;
}

}  // namespace phase::infrastructure::rendering

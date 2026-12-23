#include "test_support/cpu_reference/loss_calculator_with_l1.h"

#include <cmath>

namespace phase::core::geometry {

std::shared_ptr<domain::frame::ImageLoss> LossCalculatorWithL1::Run(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target) {
  const Eigen::Index rows = rendered.red().rows();
  const Eigen::Index cols = rendered.red().cols();
  if (!rendered.IsComparableTo(target)) {
    return nullptr;
  }

  const double element_count = 3.0 * static_cast<double>(rows) * static_cast<double>(cols);
  const float gradient_scale = static_cast<float>(1.0 / element_count);
  std::shared_ptr<domain::frame::ImageLoss> loss = std::make_shared<domain::frame::ImageLoss>();
  const double absolute_sum =
      AccumulateChannel(rendered.red(), target.red(), gradient_scale, &loss->gradient().red()) +
      AccumulateChannel(rendered.green(), target.green(), gradient_scale,
                        &loss->gradient().green()) +
      AccumulateChannel(rendered.blue(), target.blue(), gradient_scale, &loss->gradient().blue());
  loss->set_value(absolute_sum / element_count);
  return loss;
}

double LossCalculatorWithL1::AccumulateChannel(const Eigen::MatrixXf& rendered,
                                               const Eigen::MatrixXf& target, float gradient_scale,
                                               Eigen::MatrixXf* gradient) {
  gradient->resize(rendered.rows(), rendered.cols());
  double absolute_sum = 0.0;
  for (Eigen::Index col = 0; col < rendered.cols(); ++col) {
    for (Eigen::Index row = 0; row < rendered.rows(); ++row) {
      const double difference =
          static_cast<double>(rendered(row, col)) - static_cast<double>(target(row, col));
      absolute_sum += std::abs(difference);
      const float sign = difference > 0.0 ? 1.0f : (difference < 0.0 ? -1.0f : 0.0f);
      (*gradient)(row, col) = sign * gradient_scale;
    }
  }
  return absolute_sum;
}

}  // namespace phase::core::geometry

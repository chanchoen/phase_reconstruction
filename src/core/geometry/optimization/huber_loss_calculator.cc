#include "core/geometry/optimization/huber_loss_calculator.h"

#include <cmath>

namespace phase::core::geometry {

double HuberLoss::cost() const {
  return cost_;
}

void HuberLoss::set_cost(double cost) {
  cost_ = cost;
}

double HuberLoss::weight() const {
  return weight_;
}

void HuberLoss::set_weight(double weight) {
  weight_ = weight;
}

HuberLoss HuberLossCalculator::Run(double squared_error, double scale) {
  const double error = std::sqrt(squared_error);
  HuberLoss loss;
  if (error <= scale) {
    loss.set_cost(squared_error);
    return loss;
  }
  loss.set_cost(2.0 * scale * error - scale * scale);
  loss.set_weight(scale / error);
  return loss;
}

}  // namespace phase::core::geometry

#ifndef CORE_GEOMETRY_OPTIMIZATION_HUBER_LOSS_CALCULATOR_H_
#define CORE_GEOMETRY_OPTIMIZATION_HUBER_LOSS_CALCULATOR_H_

namespace phase::core::geometry {

class HuberLoss {
 public:
  double cost() const;
  void set_cost(double cost);
  double weight() const;
  void set_weight(double weight);

 private:
  double cost_ = 0.0;
  double weight_ = 1.0;
};

class HuberLossCalculator {
 public:
  static HuberLoss Run(double squared_error, double scale);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_OPTIMIZATION_HUBER_LOSS_CALCULATOR_H_

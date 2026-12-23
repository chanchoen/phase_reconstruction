#ifndef CORE_GEOMETRY_METRIC_REGISTRATION_STATISTICS_CALCULATOR_H_
#define CORE_GEOMETRY_METRIC_REGISTRATION_STATISTICS_CALCULATOR_H_

#include <cstddef>

#include "domain/frame/sparse_model.h"

namespace phase::core::geometry {

class RegistrationStatistics {
 public:
  std::size_t input_count() const;
  void set_input_count(std::size_t input_count);
  std::size_t registered_count() const;
  void set_registered_count(std::size_t registered_count);
  std::size_t unregistered_count() const;
  void set_unregistered_count(std::size_t unregistered_count);
  double registration_ratio() const;
  void set_registration_ratio(double registration_ratio);
  long unregistered_percent() const;
  void set_unregistered_percent(long unregistered_percent);

 private:
  std::size_t input_count_ = 0;
  std::size_t registered_count_ = 0;
  std::size_t unregistered_count_ = 0;
  double registration_ratio_ = 0.0;
  long unregistered_percent_ = 0;
};

class RegistrationStatisticsCalculator {
 public:
  static RegistrationStatistics Run(std::size_t input_count, std::size_t registered_count);
  static RegistrationStatistics Run(std::size_t input_count,
                                    const domain::frame::SparseModel& model);

 private:
  static constexpr double kPercent_ = 100.0;
  static constexpr double kRatioResolution_ = 1000.0;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_METRIC_REGISTRATION_STATISTICS_CALCULATOR_H_

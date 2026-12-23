#include "core/geometry/metric/registration_statistics_calculator.h"

#include <algorithm>
#include <cmath>

namespace phase::core::geometry {

std::size_t RegistrationStatistics::input_count() const {
  return input_count_;
}

void RegistrationStatistics::set_input_count(std::size_t input_count) {
  input_count_ = input_count;
}

std::size_t RegistrationStatistics::registered_count() const {
  return registered_count_;
}

void RegistrationStatistics::set_registered_count(std::size_t registered_count) {
  registered_count_ = registered_count;
}

std::size_t RegistrationStatistics::unregistered_count() const {
  return unregistered_count_;
}

void RegistrationStatistics::set_unregistered_count(std::size_t unregistered_count) {
  unregistered_count_ = unregistered_count;
}

double RegistrationStatistics::registration_ratio() const {
  return registration_ratio_;
}

void RegistrationStatistics::set_registration_ratio(double registration_ratio) {
  registration_ratio_ = registration_ratio;
}

long RegistrationStatistics::unregistered_percent() const {
  return unregistered_percent_;
}

void RegistrationStatistics::set_unregistered_percent(long unregistered_percent) {
  unregistered_percent_ = unregistered_percent;
}

RegistrationStatistics RegistrationStatisticsCalculator::Run(std::size_t input_count,
                                                             std::size_t registered_count) {
  RegistrationStatistics statistics;
  statistics.set_input_count(input_count);
  statistics.set_registered_count(registered_count);
  const std::size_t unregistered_count = input_count - std::min(input_count, registered_count);
  statistics.set_unregistered_count(unregistered_count);
  if (input_count == 0) {
    return statistics;
  }
  const double input = static_cast<double>(input_count);
  statistics.set_registration_ratio(
      std::round(kRatioResolution_ * static_cast<double>(registered_count) / input) /
      kRatioResolution_);
  statistics.set_unregistered_percent(
      std::lround(kPercent_ * static_cast<double>(unregistered_count) / input));
  return statistics;
}

RegistrationStatistics RegistrationStatisticsCalculator::Run(
    std::size_t input_count, const domain::frame::SparseModel& model) {
  return Run(input_count, model.images().size() + model.skipped_images().size());
}

}  // namespace phase::core::geometry

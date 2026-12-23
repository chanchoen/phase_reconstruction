#include "core/geometry/metric/image_metric_calculator.h"

#include <cmath>
#include <limits>

namespace phase::core::geometry {

double ImageMetrics::mean_squared_error() const {
  return mean_squared_error_;
}

void ImageMetrics::set_mean_squared_error(double mean_squared_error) {
  mean_squared_error_ = mean_squared_error;
}

double ImageMetrics::peak_signal_to_noise_ratio() const {
  return peak_signal_to_noise_ratio_;
}

void ImageMetrics::set_peak_signal_to_noise_ratio(double peak_signal_to_noise_ratio) {
  peak_signal_to_noise_ratio_ = peak_signal_to_noise_ratio;
}

std::optional<ImageMetrics> ImageMetricCalculator::Run(const domain::frame::RenderedImage& rendered,
                                                       const domain::frame::RenderedImage& target) {
  const Eigen::Index rows = rendered.red().rows();
  const Eigen::Index cols = rendered.red().cols();
  if (!rendered.IsComparableTo(target)) {
    return std::nullopt;
  }

  const double element_count = 3.0 * static_cast<double>(rows) * static_cast<double>(cols);
  ImageMetrics metrics;
  const double mean_squared_error = (SumSquaredDifference(rendered.red(), target.red()) +
                                     SumSquaredDifference(rendered.green(), target.green()) +
                                     SumSquaredDifference(rendered.blue(), target.blue())) /
                                    element_count;
  metrics.set_mean_squared_error(mean_squared_error);
  metrics.set_peak_signal_to_noise_ratio(PeakSignalToNoiseRatio(mean_squared_error));
  return metrics;
}

double ImageMetricCalculator::PeakSignalToNoiseRatio(double mean_squared_error) {
  return mean_squared_error > 0.0 ? -10.0 * std::log10(mean_squared_error)
                                  : std::numeric_limits<double>::infinity();
}

double ImageMetricCalculator::SumSquaredDifference(const Eigen::MatrixXf& rendered,
                                                   const Eigen::MatrixXf& target) {
  double sum = 0.0;
  for (Eigen::Index col = 0; col < rendered.cols(); ++col) {
    for (Eigen::Index row = 0; row < rendered.rows(); ++row) {
      const double difference =
          static_cast<double>(rendered(row, col)) - static_cast<double>(target(row, col));
      sum += difference * difference;
    }
  }
  return sum;
}

}  // namespace phase::core::geometry

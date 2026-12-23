#ifndef CORE_GEOMETRY_METRIC_IMAGE_METRIC_CALCULATOR_H_
#define CORE_GEOMETRY_METRIC_IMAGE_METRIC_CALCULATOR_H_

#include <optional>

#include "domain/frame/rendered_image.h"

namespace phase::core::geometry {

class ImageMetrics {
 public:
  double mean_squared_error() const;
  void set_mean_squared_error(double mean_squared_error);
  double peak_signal_to_noise_ratio() const;
  void set_peak_signal_to_noise_ratio(double peak_signal_to_noise_ratio);

 private:
  double mean_squared_error_ = 0.0;
  double peak_signal_to_noise_ratio_ = 0.0;
};

class ImageMetricCalculator {
 public:
  static std::optional<ImageMetrics> Run(const domain::frame::RenderedImage& rendered,
                                         const domain::frame::RenderedImage& target);
  static double PeakSignalToNoiseRatio(double mean_squared_error);

 private:
  static double SumSquaredDifference(const Eigen::MatrixXf& rendered,
                                     const Eigen::MatrixXf& target);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_METRIC_IMAGE_METRIC_CALCULATOR_H_

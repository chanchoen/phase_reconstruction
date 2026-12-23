#include "test_support/cpu_reference/loss_calculator_with_dssim.h"

#include <cmath>

namespace phase::core::geometry {

std::shared_ptr<domain::frame::ImageLoss> LossCalculatorWithDssim::Run(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target) {
  const Eigen::Index rows = rendered.red().rows();
  const Eigen::Index cols = rendered.red().cols();
  if (!rendered.IsComparableTo(target)) {
    return nullptr;
  }

  const double element_count = 3.0 * static_cast<double>(rows) * static_cast<double>(cols);
  const double loss_gradient_per_ssim = -0.5 / element_count;
  std::shared_ptr<domain::frame::ImageLoss> loss = std::make_shared<domain::frame::ImageLoss>();
  const double ssim_sum = AccumulateChannel(rendered.red(), target.red(), loss_gradient_per_ssim,
                                            &loss->gradient().red()) +
                          AccumulateChannel(rendered.green(), target.green(),
                                            loss_gradient_per_ssim, &loss->gradient().green()) +
                          AccumulateChannel(rendered.blue(), target.blue(), loss_gradient_per_ssim,
                                            &loss->gradient().blue());
  loss->set_value(0.5 * (1.0 - ssim_sum / element_count));
  return loss;
}

double LossCalculatorWithDssim::AccumulateChannel(const Eigen::MatrixXf& rendered,
                                                  const Eigen::MatrixXf& target,
                                                  double loss_gradient_per_ssim,
                                                  Eigen::MatrixXf* gradient) {
  const Eigen::MatrixXd x = rendered.cast<double>();
  const Eigen::MatrixXd y = target.cast<double>();
  const Eigen::MatrixXd window_mass =
      Convolve(Eigen::MatrixXd::Ones(rendered.rows(), rendered.cols()));
  const Eigen::ArrayXXd mean_x = (Convolve(x).array() / window_mass.array());
  const Eigen::ArrayXXd mean_y = (Convolve(y).array() / window_mass.array());
  const Eigen::ArrayXXd variance_x =
      Convolve(x.cwiseProduct(x)).array() / window_mass.array() - mean_x.square();
  const Eigen::ArrayXXd variance_y =
      Convolve(y.cwiseProduct(y)).array() / window_mass.array() - mean_y.square();
  const Eigen::ArrayXXd covariance =
      Convolve(x.cwiseProduct(y)).array() / window_mass.array() - mean_x * mean_y;

  const Eigen::ArrayXXd luminance_numerator = 2.0 * mean_x * mean_y + kC1_;
  const Eigen::ArrayXXd structure_numerator = 2.0 * covariance + kC2_;
  const Eigen::ArrayXXd luminance_denominator = mean_x.square() + mean_y.square() + kC1_;
  const Eigen::ArrayXXd structure_denominator = variance_x + variance_y + kC2_;
  const Eigen::ArrayXXd ssim =
      (luminance_numerator * structure_numerator) / (luminance_denominator * structure_denominator);

  const Eigen::ArrayXXd mean_gradient =
      loss_gradient_per_ssim * ssim *
      (2.0 * mean_y / luminance_numerator - 2.0 * mean_x / luminance_denominator);
  const Eigen::ArrayXXd variance_gradient = -loss_gradient_per_ssim * ssim / structure_denominator;
  const Eigen::ArrayXXd covariance_gradient =
      2.0 * loss_gradient_per_ssim * ssim / structure_numerator;

  const Eigen::ArrayXXd first_order_term =
      mean_gradient - 2.0 * mean_x * variance_gradient - mean_y * covariance_gradient;
  const Eigen::ArrayXXd image_gradient =
      Convolve((first_order_term / window_mass.array()).matrix()).array() +
      2.0 * x.array() * Convolve((variance_gradient / window_mass.array()).matrix()).array() +
      y.array() * Convolve((covariance_gradient / window_mass.array()).matrix()).array();
  *gradient = image_gradient.matrix().cast<float>();
  return ssim.sum();
}

Eigen::MatrixXd LossCalculatorWithDssim::Convolve(const Eigen::MatrixXd& image) {
  const Eigen::VectorXd weights = WindowWeights();
  const Eigen::Index rows = image.rows();
  const Eigen::Index cols = image.cols();
  Eigen::MatrixXd vertical = Eigen::MatrixXd::Zero(rows, cols);
  for (Eigen::Index col = 0; col < cols; ++col) {
    for (Eigen::Index row = 0; row < rows; ++row) {
      double sum = 0.0;
      for (int offset = -kWindowRadius_; offset <= kWindowRadius_; ++offset) {
        const Eigen::Index source = row + offset;
        if (source >= 0 && source < rows) {
          sum += weights(offset + kWindowRadius_) * image(source, col);
        }
      }
      vertical(row, col) = sum;
    }
  }
  Eigen::MatrixXd result = Eigen::MatrixXd::Zero(rows, cols);
  for (Eigen::Index col = 0; col < cols; ++col) {
    for (int offset = -kWindowRadius_; offset <= kWindowRadius_; ++offset) {
      const Eigen::Index source = col + offset;
      if (source >= 0 && source < cols) {
        result.col(col) += weights(offset + kWindowRadius_) * vertical.col(source);
      }
    }
  }
  return result;
}

Eigen::VectorXd LossCalculatorWithDssim::WindowWeights() {
  Eigen::VectorXd weights(2 * kWindowRadius_ + 1);
  for (int offset = -kWindowRadius_; offset <= kWindowRadius_; ++offset) {
    const double distance = static_cast<double>(offset);
    weights(offset + kWindowRadius_) =
        std::exp(-distance * distance / (2.0 * kWindowSigma_ * kWindowSigma_));
  }
  return weights / weights.sum();
}

}  // namespace phase::core::geometry

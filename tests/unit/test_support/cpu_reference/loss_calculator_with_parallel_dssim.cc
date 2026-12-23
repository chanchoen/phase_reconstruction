#include "test_support/cpu_reference/loss_calculator_with_parallel_dssim.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>

#include "wrapped_external/tbb_include.h"

namespace phase::core::geometry {

std::shared_ptr<domain::frame::ImageLoss> LossCalculatorWithParallelDssim::Run(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target,
    int thread_count) {
  const Eigen::Index rows = rendered.red().rows();
  const Eigen::Index cols = rendered.red().cols();
  if (!rendered.IsComparableTo(target)) {
    return nullptr;
  }
  std::optional<domain::frame::DssimWindow> window = DssimWindowCalculator::Run(rows, cols);
  if (!window.has_value()) {
    return nullptr;
  }

  std::shared_ptr<domain::frame::ImageLoss> loss = std::make_shared<domain::frame::ImageLoss>();
  loss->gradient().red().resize(rows, cols);
  loss->gradient().green().resize(rows, cols);
  loss->gradient().blue().resize(rows, cols);
  LossCalculatorWithParallelDssim calculator(rendered, target, thread_count, std::move(*window));
  calculator.gradient_ = {loss->gradient().red().data(), loss->gradient().green().data(),
                          loss->gradient().blue().data()};
  calculator.RunPass(&LossCalculatorWithParallelDssim::ConvolveMomentsVertically);
  calculator.RunPass(&LossCalculatorWithParallelDssim::EvaluateSsimTerms);
  calculator.RunPass(&LossCalculatorWithParallelDssim::ConvolveTermsVertically);
  calculator.RunPass(&LossCalculatorWithParallelDssim::EvaluateGradient);

  double ssim_sum = 0.0;
  for (const auto& column_sum : calculator.column_ssim_sums_) {
    ssim_sum += column_sum;
  }
  const double element_count = 3.0 * static_cast<double>(rows) * static_cast<double>(cols);
  loss->set_value(0.5 * (1.0 - ssim_sum / element_count));
  return loss;
}

LossCalculatorWithParallelDssim::LossCalculatorWithParallelDssim(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target,
    int thread_count, domain::frame::DssimWindow window)
    : rows_(rendered.red().rows()),
      cols_(rendered.red().cols()),
      rendered_{rendered.red().data(), rendered.green().data(), rendered.blue().data()},
      target_{target.red().data(), target.green().data(), target.blue().data()},
      window_(std::move(window)) {
  const std::array<double, domain::frame::DssimWindow::kSize_>& window_weights = window_.weights();
  for (std::size_t index = 0; index < window_weights.size(); ++index) {
    weights_[index] = static_cast<float>(window_weights[index]);
  }
  int count = thread_count;
  if (count <= 0) {
    count = std::min(kMaximumThreadCount_, std::max(1, tbb::this_task_arena::max_concurrency()));
  }
  const Eigen::Index useful = std::max<Eigen::Index>(1, cols_ / kMinimumColumnsPerThread_);
  thread_count_ = static_cast<int>(std::min<Eigen::Index>(count, useful));
  const double element_count = 3.0 * static_cast<double>(rows_) * static_cast<double>(cols_);
  loss_gradient_per_ssim_ = static_cast<float>(-0.5 / element_count);
  const std::size_t plane = static_cast<std::size_t>(rows_) * static_cast<std::size_t>(cols_);
  moments_.resize(3 * kMomentCount_ * plane);
  terms_.resize(3 * kTermCount_ * plane);
  smoothed_terms_.resize(3 * kTermCount_ * plane);
  scratch_.resize(static_cast<std::size_t>(thread_count_) * kMomentCount_ *
                  static_cast<std::size_t>(rows_));
  column_ssim_sums_.assign(static_cast<std::size_t>(cols_), 0.0);
}

void LossCalculatorWithParallelDssim::RunPass(Pass pass) {
  const Eigen::Index block = (cols_ + thread_count_ - 1) / thread_count_;
  const std::size_t scratch_size = static_cast<std::size_t>(kMomentCount_) * rows_;
  tbb::parallel_for(
      tbb::blocked_range<int>(0, thread_count_, 1),
      [this, pass, block, scratch_size](const tbb::blocked_range<int>& chunks) {
        for (int chunk = chunks.begin(); chunk < chunks.end(); ++chunk) {
          const Eigen::Index begin = std::min(cols_, chunk * block);
          const Eigen::Index end = std::min(cols_, begin + block);
          (this->*pass)(begin, end,
                        scratch_.data() + static_cast<std::size_t>(chunk) * scratch_size);
        }
      },
      tbb::simple_partitioner());
}

void LossCalculatorWithParallelDssim::ConvolveMomentsVertically(Eigen::Index begin,
                                                                Eigen::Index end, float*) {
  for (Eigen::Index col = begin; col < end; ++col) {
    for (int channel = 0; channel < 3; ++channel) {
      const float* x = rendered_[channel] + col * rows_;
      const float* y = target_[channel] + col * rows_;
      float* mean_x = MomentPlane(channel, 0, col);
      float* mean_y = MomentPlane(channel, 1, col);
      float* square_x = MomentPlane(channel, 2, col);
      float* square_y = MomentPlane(channel, 3, col);
      float* product = MomentPlane(channel, 4, col);
      std::fill(mean_x, mean_x + rows_, 0.0f);
      std::fill(mean_y, mean_y + rows_, 0.0f);
      std::fill(square_x, square_x + rows_, 0.0f);
      std::fill(square_y, square_y + rows_, 0.0f);
      std::fill(product, product + rows_, 0.0f);
      for (int offset = -kWindowRadius_; offset <= kWindowRadius_; ++offset) {
        const float weight = weights_[static_cast<std::size_t>(offset + kWindowRadius_)];
        const Eigen::Index row_begin = std::max<Eigen::Index>(0, -offset);
        const Eigen::Index row_end = std::min<Eigen::Index>(rows_, rows_ - offset);
        for (Eigen::Index row = row_begin; row < row_end; ++row) {
          const float value_x = x[row + offset];
          const float value_y = y[row + offset];
          mean_x[row] += weight * value_x;
          mean_y[row] += weight * value_y;
          square_x[row] += weight * (value_x * value_x);
          square_y[row] += weight * (value_y * value_y);
          product[row] += weight * (value_x * value_y);
        }
      }
    }
  }
}

void LossCalculatorWithParallelDssim::EvaluateSsimTerms(Eigen::Index begin, Eigen::Index end,
                                                        float* scratch) {
  float* sums[kMomentCount_];
  for (int moment = 0; moment < kMomentCount_; ++moment) {
    sums[moment] = scratch + static_cast<std::size_t>(moment) * rows_;
  }
  const std::vector<double>& row_masses = window_.row_mass();
  const std::vector<double>& column_masses = window_.column_mass();
  for (Eigen::Index col = begin; col < end; ++col) {
    double column_sum = 0.0;
    for (int channel = 0; channel < 3; ++channel) {
      for (int moment = 0; moment < kMomentCount_; ++moment) {
        std::fill(sums[moment], sums[moment] + rows_, 0.0f);
      }
      const Eigen::Index offset_begin = std::max<Eigen::Index>(-kWindowRadius_, -col);
      const Eigen::Index offset_end = std::min<Eigen::Index>(kWindowRadius_, cols_ - 1 - col);
      for (Eigen::Index offset = offset_begin; offset <= offset_end; ++offset) {
        const float weight = weights_[static_cast<std::size_t>(offset + kWindowRadius_)];
        for (int moment = 0; moment < kMomentCount_; ++moment) {
          const float* source = MomentPlane(channel, moment, col + offset);
          float* sum = sums[moment];
          for (Eigen::Index row = 0; row < rows_; ++row) {
            sum[row] += weight * source[row];
          }
        }
      }
      float* mean_term = TermPlane(&terms_, channel, 0, col);
      float* variance_term = TermPlane(&terms_, channel, 1, col);
      float* covariance_term = TermPlane(&terms_, channel, 2, col);
      const double column_mass = column_masses[static_cast<std::size_t>(col)];
      for (Eigen::Index row = 0; row < rows_; ++row) {
        const float mass =
            static_cast<float>(row_masses[static_cast<std::size_t>(row)] * column_mass);
        const float mean_x = sums[0][row] / mass;
        const float mean_y = sums[1][row] / mass;
        const float variance_x = sums[2][row] / mass - mean_x * mean_x;
        const float variance_y = sums[3][row] / mass - mean_y * mean_y;
        const float covariance = sums[4][row] / mass - mean_x * mean_y;
        const float luminance_numerator = 2.0f * mean_x * mean_y + kC1_;
        const float structure_numerator = 2.0f * covariance + kC2_;
        const float luminance_denominator = mean_x * mean_x + mean_y * mean_y + kC1_;
        const float structure_denominator = variance_x + variance_y + kC2_;
        const float ssim = (luminance_numerator * structure_numerator) /
                           (luminance_denominator * structure_denominator);
        column_sum += static_cast<double>(ssim);
        const float scaled_ssim = loss_gradient_per_ssim_ * ssim;
        const float mean_gradient = scaled_ssim * (2.0f * mean_y / luminance_numerator -
                                                   2.0f * mean_x / luminance_denominator);
        const float variance_gradient = -scaled_ssim / structure_denominator;
        const float covariance_gradient = 2.0f * scaled_ssim / structure_numerator;
        const float first_order =
            mean_gradient - 2.0f * mean_x * variance_gradient - mean_y * covariance_gradient;
        mean_term[row] = first_order / mass;
        variance_term[row] = variance_gradient / mass;
        covariance_term[row] = covariance_gradient / mass;
      }
    }
    column_ssim_sums_[static_cast<std::size_t>(col)] = column_sum;
  }
}

void LossCalculatorWithParallelDssim::ConvolveTermsVertically(Eigen::Index begin, Eigen::Index end,
                                                              float*) {
  for (Eigen::Index col = begin; col < end; ++col) {
    for (int channel = 0; channel < 3; ++channel) {
      for (int term = 0; term < kTermCount_; ++term) {
        const float* source = TermPlane(&terms_, channel, term, col);
        float* destination = TermPlane(&smoothed_terms_, channel, term, col);
        std::fill(destination, destination + rows_, 0.0f);
        for (int offset = -kWindowRadius_; offset <= kWindowRadius_; ++offset) {
          const float weight = weights_[static_cast<std::size_t>(offset + kWindowRadius_)];
          const Eigen::Index row_begin = std::max<Eigen::Index>(0, -offset);
          const Eigen::Index row_end = std::min<Eigen::Index>(rows_, rows_ - offset);
          for (Eigen::Index row = row_begin; row < row_end; ++row) {
            destination[row] += weight * source[row + offset];
          }
        }
      }
    }
  }
}

void LossCalculatorWithParallelDssim::EvaluateGradient(Eigen::Index begin, Eigen::Index end,
                                                       float* scratch) {
  float* sums[kTermCount_];
  for (int term = 0; term < kTermCount_; ++term) {
    sums[term] = scratch + static_cast<std::size_t>(term) * rows_;
  }
  for (Eigen::Index col = begin; col < end; ++col) {
    for (int channel = 0; channel < 3; ++channel) {
      for (int term = 0; term < kTermCount_; ++term) {
        std::fill(sums[term], sums[term] + rows_, 0.0f);
      }
      const Eigen::Index offset_begin = std::max<Eigen::Index>(-kWindowRadius_, -col);
      const Eigen::Index offset_end = std::min<Eigen::Index>(kWindowRadius_, cols_ - 1 - col);
      for (Eigen::Index offset = offset_begin; offset <= offset_end; ++offset) {
        const float weight = weights_[static_cast<std::size_t>(offset + kWindowRadius_)];
        for (int term = 0; term < kTermCount_; ++term) {
          const float* source = TermPlane(&smoothed_terms_, channel, term, col + offset);
          float* sum = sums[term];
          for (Eigen::Index row = 0; row < rows_; ++row) {
            sum[row] += weight * source[row];
          }
        }
      }
      const float* x = rendered_[channel] + col * rows_;
      const float* y = target_[channel] + col * rows_;
      float* gradient = gradient_[channel] + col * rows_;
      for (Eigen::Index row = 0; row < rows_; ++row) {
        gradient[row] = sums[0][row] + 2.0f * x[row] * sums[1][row] + y[row] * sums[2][row];
      }
    }
  }
}

float* LossCalculatorWithParallelDssim::MomentPlane(int channel, int moment, Eigen::Index col) {
  const std::size_t plane = static_cast<std::size_t>(channel * kMomentCount_ + moment);
  return moments_.data() + (plane * static_cast<std::size_t>(cols_) + col) * rows_;
}

float* LossCalculatorWithParallelDssim::TermPlane(std::vector<float>* planes, int channel, int term,
                                                  Eigen::Index col) {
  const std::size_t plane = static_cast<std::size_t>(channel * kTermCount_ + term);
  return planes->data() + (plane * static_cast<std::size_t>(cols_) + col) * rows_;
}

}  // namespace phase::core::geometry

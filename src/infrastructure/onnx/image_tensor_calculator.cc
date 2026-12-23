#include "infrastructure/onnx/image_tensor_calculator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace phase::infrastructure::onnx {

InferenceTensor ImageTensorCalculator::Run(const domain::frame::RgbImage& image,
                                           const ImageTensorSettings& settings) {
  ValidateInput(image, settings);
  const std::vector<float> row_resampled = ResampleRows(
      image, CalculateAxisWeights(image.height(), settings.height()), settings.height());
  std::vector<float> values =
      ResampleColumns(row_resampled, CalculateAxisWeights(image.width(), settings.width()),
                      static_cast<std::size_t>(image.width()) * kChannelCount_, settings,
                      CalculateNormalization(settings));
  return InferenceTensor::Own<float>(
      std::move(values),
      {1, static_cast<std::int64_t>(kChannelCount_), settings.height(), settings.width()});
}

void ImageTensorCalculator::ValidateInput(const domain::frame::RgbImage& image,
                                          const ImageTensorSettings& settings) {
  if (!image.IsValid()) {
    throw std::invalid_argument("Cannot make a model input from an empty image.");
  }
  if (settings.width() < 1 || settings.height() < 1) {
    throw std::invalid_argument("The model input size must be at least one pixel.");
  }
  for (const auto& deviation : settings.standard_deviation()) {
    if (deviation == 0.0f) {
      throw std::invalid_argument("The normalization standard deviation cannot be zero.");
    }
  }
}

std::vector<float> ImageTensorCalculator::ResampleRows(const domain::frame::RgbImage& image,
                                                       const AxisWeights& row_weights,
                                                       int target_height) {
  const std::size_t source_row_values = static_cast<std::size_t>(image.width()) * kChannelCount_;
  const std::vector<std::uint8_t>& pixels = image.pixels();
  std::vector<float> row_resampled(static_cast<std::size_t>(target_height) * source_row_values,
                                   0.0f);
  for (int target_row = 0; target_row < target_height; ++target_row) {
    float* destination =
        row_resampled.data() + static_cast<std::size_t>(target_row) * source_row_values;
    for (const auto& entry : row_weights[static_cast<std::size_t>(target_row)]) {
      const std::uint8_t* source =
          pixels.data() + static_cast<std::size_t>(entry.source()) * source_row_values;
      const float weight = entry.weight();
      for (std::size_t value = 0; value < source_row_values; ++value) {
        destination[value] += weight * static_cast<float>(source[value]);
      }
    }
  }
  return row_resampled;
}

ImageTensorCalculator::ChannelNormalization ImageTensorCalculator::CalculateNormalization(
    const ImageTensorSettings& settings) {
  ChannelNormalization normalization;
  for (std::size_t channel = 0; channel < kChannelCount_; ++channel) {
    normalization.scale[channel] = 1.0f / (kMaxByteValue_ * settings.standard_deviation()[channel]);
    normalization.offset[channel] =
        -settings.mean()[channel] / settings.standard_deviation()[channel];
  }
  return normalization;
}

std::vector<float> ImageTensorCalculator::ResampleColumns(
    const std::vector<float>& row_resampled, const AxisWeights& column_weights,
    std::size_t source_row_values, const ImageTensorSettings& settings,
    const ChannelNormalization& normalization) {
  const std::size_t plane_size =
      static_cast<std::size_t>(settings.width()) * static_cast<std::size_t>(settings.height());
  std::vector<float> values(kChannelCount_ * plane_size);
  for (int target_row = 0; target_row < settings.height(); ++target_row) {
    const float* source =
        row_resampled.data() + static_cast<std::size_t>(target_row) * source_row_values;
    for (int target_column = 0; target_column < settings.width(); ++target_column) {
      const std::array<float, kChannelCount_> sums =
          SumWeightedPixels(source, column_weights[static_cast<std::size_t>(target_column)]);
      const std::size_t pixel_index =
          static_cast<std::size_t>(target_row) * static_cast<std::size_t>(settings.width()) +
          static_cast<std::size_t>(target_column);
      for (std::size_t channel = 0; channel < kChannelCount_; ++channel) {
        values[channel * plane_size + pixel_index] =
            sums[channel] * normalization.scale[channel] + normalization.offset[channel];
      }
    }
  }
  return values;
}

std::array<float, ImageTensorCalculator::kChannelCount_> ImageTensorCalculator::SumWeightedPixels(
    const float* source_row, const std::vector<core::geometry::AreaAverageWeight>& weights) {
  std::array<float, kChannelCount_> sums = {};
  for (const auto& entry : weights) {
    const float* pixel = source_row + static_cast<std::size_t>(entry.source()) * kChannelCount_;
    const float weight = entry.weight();
    for (std::size_t channel = 0; channel < kChannelCount_; ++channel) {
      sums[channel] += weight * pixel[channel];
    }
  }
  return sums;
}

std::vector<std::vector<core::geometry::AreaAverageWeight>>
ImageTensorCalculator::CalculateAxisWeights(int source_length, int target_length) {
  if (target_length <= source_length) {
    return core::geometry::AreaAverageWeightCalculator::Run(source_length, target_length);
  }
  std::vector<std::vector<core::geometry::AreaAverageWeight>> weights(
      static_cast<std::size_t>(target_length));
  const double ratio = static_cast<double>(source_length) / static_cast<double>(target_length);
  for (int target_index = 0; target_index < target_length; ++target_index) {
    const double position = std::clamp((static_cast<double>(target_index) + 0.5) * ratio - 0.5, 0.0,
                                       static_cast<double>(source_length - 1));
    const std::int64_t first = static_cast<std::int64_t>(std::floor(position));
    const std::int64_t second = std::min<std::int64_t>(first + 1, source_length - 1);
    const float second_weight = static_cast<float>(position - static_cast<double>(first));
    std::vector<core::geometry::AreaAverageWeight>& entries =
        weights[static_cast<std::size_t>(target_index)];
    core::geometry::AreaAverageWeight first_entry;
    first_entry.set_source(first);
    first_entry.set_weight(1.0f - second_weight);
    entries.push_back(first_entry);
    if (second != first && second_weight > 0.0f) {
      core::geometry::AreaAverageWeight second_entry;
      second_entry.set_source(second);
      second_entry.set_weight(second_weight);
      entries.push_back(second_entry);
    }
  }
  return weights;
}

int ImageTensorSettings::width() const {
  return width_;
}

void ImageTensorSettings::set_width(int width) {
  width_ = width;
}

int ImageTensorSettings::height() const {
  return height_;
}

void ImageTensorSettings::set_height(int height) {
  height_ = height;
}

const std::array<float, 3>& ImageTensorSettings::mean() const {
  return mean_;
}

std::array<float, 3>& ImageTensorSettings::mean() {
  return mean_;
}

void ImageTensorSettings::set_mean(const std::array<float, 3>& mean) {
  mean_ = mean;
}

const std::array<float, 3>& ImageTensorSettings::standard_deviation() const {
  return standard_deviation_;
}

std::array<float, 3>& ImageTensorSettings::standard_deviation() {
  return standard_deviation_;
}

void ImageTensorSettings::set_standard_deviation(const std::array<float, 3>& standard_deviation) {
  standard_deviation_ = standard_deviation;
}

}  // namespace phase::infrastructure::onnx

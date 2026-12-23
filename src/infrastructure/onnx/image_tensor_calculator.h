#ifndef INFRASTRUCTURE_ONNX_IMAGE_TENSOR_CALCULATOR_H_
#define INFRASTRUCTURE_ONNX_IMAGE_TENSOR_CALCULATOR_H_

#include <array>
#include <cstddef>
#include <vector>

#include "core/geometry/image/area_average_weight_calculator.h"
#include "domain/frame/rgb_image.h"
#include "infrastructure/onnx/inference_runtime.h"

namespace phase::infrastructure::onnx {

class ImageTensorSettings {
 public:
  int width() const;
  void set_width(int width);
  int height() const;
  void set_height(int height);
  const std::array<float, 3>& mean() const;
  std::array<float, 3>& mean();
  void set_mean(const std::array<float, 3>& mean);
  const std::array<float, 3>& standard_deviation() const;
  std::array<float, 3>& standard_deviation();
  void set_standard_deviation(const std::array<float, 3>& standard_deviation);

 private:
  int width_ = 0;
  int height_ = 0;
  std::array<float, 3> mean_ = {0.485f, 0.456f, 0.406f};
  std::array<float, 3> standard_deviation_ = {0.229f, 0.224f, 0.225f};
};

class ImageTensorCalculator {
 public:
  static InferenceTensor Run(const domain::frame::RgbImage& image,
                             const ImageTensorSettings& settings);

 private:
  static constexpr std::size_t kChannelCount_ = domain::frame::RgbImage::kChannelCount_;
  static constexpr float kMaxByteValue_ = 255.0f;

  using AxisWeights = std::vector<std::vector<core::geometry::AreaAverageWeight>>;

  struct ChannelNormalization {
    std::array<float, kChannelCount_> scale = {};
    std::array<float, kChannelCount_> offset = {};
  };

  static void ValidateInput(const domain::frame::RgbImage& image,
                            const ImageTensorSettings& settings);
  static std::vector<float> ResampleRows(const domain::frame::RgbImage& image,
                                         const AxisWeights& row_weights, int target_height);
  static ChannelNormalization CalculateNormalization(const ImageTensorSettings& settings);
  static std::vector<float> ResampleColumns(const std::vector<float>& row_resampled,
                                            const AxisWeights& column_weights,
                                            std::size_t source_row_values,
                                            const ImageTensorSettings& settings,
                                            const ChannelNormalization& normalization);
  static std::array<float, kChannelCount_> SumWeightedPixels(
      const float* source_row, const std::vector<core::geometry::AreaAverageWeight>& weights);
  static AxisWeights CalculateAxisWeights(int source_length, int target_length);
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_IMAGE_TENSOR_CALCULATOR_H_

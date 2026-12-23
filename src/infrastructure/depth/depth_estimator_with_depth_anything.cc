#include "infrastructure/depth/depth_estimator_with_depth_anything.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>

#include "infrastructure/onnx/image_tensor_calculator.h"

namespace phase::infrastructure::depth {

DepthEstimatorWithDepthAnything::DepthEstimatorWithDepthAnything(
    std::shared_ptr<onnx::InferenceRuntime> runtime, std::filesystem::path model_file,
    std::filesystem::path compiled_model_cache_directory)
    : runtime_(std::move(runtime)),
      model_file_(std::move(model_file)),
      compiled_model_cache_directory_(std::move(compiled_model_cache_directory)) {
  if (runtime_ == nullptr) {
    throw std::invalid_argument("The depth estimator needs an inference runtime.");
  }
}

std::vector<core::ports::EstimatedDepth> DepthEstimatorWithDepthAnything::EstimateBackend(
    const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images) {
  const std::lock_guard<std::mutex> lock(mutex_);
  std::vector<core::ports::EstimatedDepth> estimates;
  estimates.reserve(images.size());
  std::size_t first_index = 0;
  while (first_index < images.size()) {
    const std::size_t view_count = CountRunViews(images, first_index);
    std::vector<core::ports::EstimatedDepth> run = EstimateViewRun(images, first_index, view_count);
    std::move(run.begin(), run.end(), std::back_inserter(estimates));
    first_index += view_count;
  }
  return estimates;
}

std::size_t DepthEstimatorWithDepthAnything::CountRunViews(
    const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images,
    std::size_t first_index) {
  const InputSize size = CalculateInputSize(*images[first_index]);
  std::size_t view_count = 1;
  while (first_index + view_count < images.size() && view_count < kViewsPerRun_ &&
         CalculateInputSize(*images[first_index + view_count]) == size) {
    view_count += 1;
  }
  return view_count;
}

DepthEstimatorWithDepthAnything::InputSize DepthEstimatorWithDepthAnything::CalculateInputSize(
    const domain::frame::RgbImage& image) {
  const double scale = static_cast<double>(kLongSide_) /
                       static_cast<double>(std::max(image.width(), image.height()));
  InputSize size;
  size.width =
      std::max(static_cast<int>(std::lround(image.width() * scale / kPatchSize_)), 1) * kPatchSize_;
  size.height = std::max(static_cast<int>(std::lround(image.height() * scale / kPatchSize_)), 1) *
                kPatchSize_;
  return size;
}

std::vector<core::ports::EstimatedDepth> DepthEstimatorWithDepthAnything::EstimateViewRun(
    const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images,
    std::size_t first_index, std::size_t view_count) {
  const InputSize size = CalculateInputSize(*images[first_index]);
  LoadSession(size);
  const std::vector<std::string> output_names = {kDepthOutput_, kConfidenceOutput_};
  const std::vector<onnx::InferenceTensor> outputs = session_->Run(
      {{kImageInput_, CalculateRunInput(images, first_index, view_count, size)}}, output_names);
  if (outputs.size() != output_names.size()) {
    throw std::runtime_error("The depth model did not return depth and confidence.");
  }
  std::vector<core::ports::EstimatedDepth> estimates(view_count);
  for (std::size_t view_index = 0; view_index < view_count; ++view_index) {
    estimates[view_index].depth() = CalculatePlane(outputs.front(), view_index, size);
    estimates[view_index].confidence() = CalculatePlane(outputs.back(), view_index, size);
  }
  return estimates;
}

void DepthEstimatorWithDepthAnything::LoadSession(const InputSize& size) {
  if (session_ != nullptr && session_size_ == size) {
    return;
  }
  session_.reset();
  onnx::InferenceSessionOptions options;
  options.fixed_dimensions()[kViewsDimension_] = static_cast<std::int64_t>(kViewsPerRun_);
  options.fixed_dimensions()[kHeightDimension_] = size.height;
  options.fixed_dimensions()[kWidthDimension_] = size.width;
  options.set_is_quantized_weight_folding(true);
  options.set_is_coreml_matmul_add_fusion(false);
  options.set_compiled_model_cache_directory(compiled_model_cache_directory_);
  session_ = runtime_->Load(model_file_, options);
  session_size_ = size;
}

onnx::InferenceTensor DepthEstimatorWithDepthAnything::CalculateRunInput(
    const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images,
    std::size_t first_index, std::size_t view_count, const InputSize& size) {
  onnx::ImageTensorSettings settings;
  settings.set_width(size.width);
  settings.set_height(size.height);
  settings.set_mean({0.0f, 0.0f, 0.0f});
  settings.set_standard_deviation({1.0f, 1.0f, 1.0f});
  const std::size_t view_size = domain::frame::RgbImage::kChannelCount_ *
                                static_cast<std::size_t>(size.width) *
                                static_cast<std::size_t>(size.height);
  std::vector<float> values(kViewsPerRun_ * view_size);
  for (std::size_t view_index = 0; view_index < view_count; ++view_index) {
    const onnx::InferenceTensor tensor =
        onnx::ImageTensorCalculator::Run(*images[first_index + view_index], settings);
    const std::span<const float> pixels = tensor.values<float>();
    std::copy(pixels.begin(), pixels.end(),
              values.begin() + static_cast<std::ptrdiff_t>(view_index * view_size));
  }
  const std::ptrdiff_t last_view_offset = static_cast<std::ptrdiff_t>((view_count - 1) * view_size);
  for (std::size_t view_index = view_count; view_index < kViewsPerRun_; ++view_index) {
    std::copy_n(values.begin() + last_view_offset, view_size,
                values.begin() + static_cast<std::ptrdiff_t>(view_index * view_size));
  }
  return onnx::InferenceTensor::Own<float>(
      std::move(values), {static_cast<std::int64_t>(kViewsPerRun_),
                          static_cast<std::int64_t>(domain::frame::RgbImage::kChannelCount_),
                          size.height, size.width});
}

Eigen::MatrixXf DepthEstimatorWithDepthAnything::CalculatePlane(const onnx::InferenceTensor& tensor,
                                                                std::size_t view_index,
                                                                const InputSize& size) {
  const std::size_t plane_size =
      static_cast<std::size_t>(size.width) * static_cast<std::size_t>(size.height);
  const std::span<const float> values = tensor.values<float>();
  if (values.size() != kViewsPerRun_ * plane_size) {
    throw std::runtime_error("The depth model returned a map of an unexpected size.");
  }
  return Eigen::Map<const Eigen::Matrix<float, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>>(
      values.data() + view_index * plane_size, size.height, size.width);
}

}  // namespace phase::infrastructure::depth

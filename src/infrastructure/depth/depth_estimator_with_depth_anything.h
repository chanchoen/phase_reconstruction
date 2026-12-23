#ifndef INFRASTRUCTURE_DEPTH_DEPTH_ESTIMATOR_WITH_DEPTH_ANYTHING_H_
#define INFRASTRUCTURE_DEPTH_DEPTH_ESTIMATOR_WITH_DEPTH_ANYTHING_H_

#include <cstddef>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/ports/reconstruction/depth_estimator.h"
#include "domain/frame/rgb_image.h"
#include "infrastructure/onnx/inference_runtime.h"
#include "infrastructure/onnx/inference_session.h"

namespace phase::infrastructure::depth {

class DepthEstimatorWithDepthAnything final : public core::ports::DepthEstimator {
 public:
  DepthEstimatorWithDepthAnything(std::shared_ptr<onnx::InferenceRuntime> runtime,
                                  std::filesystem::path model_file,
                                  std::filesystem::path compiled_model_cache_directory = {});

  static constexpr int kLongSide_ = 504;
  static constexpr int kPatchSize_ = 14;
  static constexpr std::size_t kViewsPerRun_ = core::ports::DepthEstimator::kViewsPerCall_;

 private:
  static constexpr const char* kImageInput_ = "image";
  static constexpr const char* kDepthOutput_ = "depth";
  static constexpr const char* kConfidenceOutput_ = "confidence";
  static constexpr const char* kViewsDimension_ = "views";
  static constexpr const char* kHeightDimension_ = "height";
  static constexpr const char* kWidthDimension_ = "width";

  struct InputSize {
    int width = 0;
    int height = 0;

    bool operator==(const InputSize&) const = default;
  };

  std::vector<core::ports::EstimatedDepth> EstimateBackend(
      const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images) override;
  static std::size_t CountRunViews(
      const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images,
      std::size_t first_index);
  static InputSize CalculateInputSize(const domain::frame::RgbImage& image);
  std::vector<core::ports::EstimatedDepth> EstimateViewRun(
      const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images,
      std::size_t first_index, std::size_t view_count);
  void LoadSession(const InputSize& size);
  static onnx::InferenceTensor CalculateRunInput(
      const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images,
      std::size_t first_index, std::size_t view_count, const InputSize& size);
  static Eigen::MatrixXf CalculatePlane(const onnx::InferenceTensor& tensor, std::size_t view_index,
                                        const InputSize& size);

  std::shared_ptr<onnx::InferenceRuntime> runtime_;
  std::filesystem::path model_file_;
  std::filesystem::path compiled_model_cache_directory_;
  std::mutex mutex_;
  std::shared_ptr<onnx::InferenceSession> session_;
  InputSize session_size_;
};

}  // namespace phase::infrastructure::depth

#endif  // INFRASTRUCTURE_DEPTH_DEPTH_ESTIMATOR_WITH_DEPTH_ANYTHING_H_

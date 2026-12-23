#ifndef CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_FEATURE_MATCHING_FLOW_H_
#define CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_FEATURE_MATCHING_FLOW_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <utility>
#include <vector>

#include "core/module/reconstruction/pose_solve/sfm_image_reader.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/image_feature_extractor.h"
#include "core/ports/reconstruction/image_feature_matcher.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/sparse_model.h"
#include "domain/frame/stored_image_size_policy.h"
#include "domain/sfm/image_features.h"
#include "domain/sfm/sfm_camera_model.h"
#include "domain/sfm/sfm_matcher.h"
#include "domain/sfm/view_graph.h"

namespace phase::core::module {

enum class FeatureMatchingFailure { kNone, kUnreadableImage, kImageSizeMismatch };

class FeatureMatchingOptions {
 public:
  domain::sfm::SfmMatcher matcher() const;
  void set_matcher(domain::sfm::SfmMatcher matcher);
  int sequential_overlap() const;
  void set_sequential_overlap(int sequential_overlap);
  bool single_camera() const;
  void set_single_camera(bool single_camera);
  domain::sfm::SfmCameraModel camera_model() const;
  void set_camera_model(domain::sfm::SfmCameraModel camera_model);
  int max_image_size() const;
  void set_max_image_size(int max_image_size);

  static constexpr int kDefaultSequentialOverlap_ = 10;
  static constexpr int kDefaultMaxImageSize_ = domain::frame::StoredImageSizePolicy::kMaxLongSide_;

 private:
  domain::sfm::SfmMatcher matcher_ = domain::sfm::SfmMatcher::kSequential;
  int sequential_overlap_ = kDefaultSequentialOverlap_;
  bool single_camera_ = true;
  domain::sfm::SfmCameraModel camera_model_ = domain::sfm::SfmCameraModel::kSimpleRadial;
  int max_image_size_ = kDefaultMaxImageSize_;
};

class FeatureMatchingResult {
 public:
  const domain::sfm::ViewGraph& graph() const;
  domain::sfm::ViewGraph& graph();
  void set_graph(const domain::sfm::ViewGraph& graph);
  FeatureMatchingFailure failure() const;
  void set_failure(FeatureMatchingFailure failure);
  const std::filesystem::path& failure_path() const;
  void set_failure_path(const std::filesystem::path& failure_path);
  const std::vector<std::pair<std::string, double>>& stage_seconds() const;
  std::vector<std::pair<std::string, double>>& stage_seconds();
  void set_stage_seconds(const std::vector<std::pair<std::string, double>>& stage_seconds);
  bool uses_loop_detection() const;
  void set_uses_loop_detection(bool uses_loop_detection);
  bool is_stopped() const;
  void set_is_stopped(bool is_stopped);

 private:
  domain::sfm::ViewGraph graph_;
  FeatureMatchingFailure failure_ = FeatureMatchingFailure::kNone;
  std::filesystem::path failure_path_;
  std::vector<std::pair<std::string, double>> stage_seconds_;
  bool uses_loop_detection_ = false;
  bool is_stopped_ = false;
};

class FeatureMatchingFlow {
 public:
  static FeatureMatchingResult Run(const SfmImages& images,
                                   const std::vector<std::string>& image_names,
                                   const FeatureMatchingOptions& options,
                                   ports::ImageFeatureExtractor& extractor,
                                   ports::ImageFeatureMatcher& matcher,
                                   std::shared_ptr<ports::ProgressReporter> progress_reporter,
                                   std::stop_token stop_token);

  static constexpr int kMinSequentialOverlap_ = 1;
  static constexpr std::size_t kPairsPerVerification_ = 256;

 private:
  struct ImageSize {
    int width = 0;
    int height = 0;
  };

  struct ExtractedFeatures {
    std::vector<domain::sfm::ImageFeatures> features;
    std::vector<ImageSize> sizes;
  };

  struct DecodedChunk {
    std::vector<domain::frame::RgbImage> images;
    std::vector<ImageSize> sizes;
    std::vector<std::uint8_t> is_decoded;
  };

  static std::optional<ExtractedFeatures> ExtractFeatures(
      const SfmImages& images, const std::vector<std::string>& image_names,
      const FeatureMatchingOptions& options, ports::ImageFeatureExtractor& extractor,
      std::shared_ptr<ports::ProgressReporter> progress_reporter, std::stop_token stop_token,
      FeatureMatchingResult* result);
  static DecodedChunk DecodeChunk(const SfmImages& images,
                                  const std::vector<std::string>& image_names, std::size_t first,
                                  std::size_t end, int max_image_size);
  static void DecodeImage(const SfmImages& images, const std::string& name, int max_image_size,
                          std::size_t index, DecodedChunk* chunk);
  static void RestoreImageScale(const ImageSize& size, const domain::frame::RgbImage& extracted,
                                domain::sfm::ImageFeatures* features);
  static bool AddImagesAndCameras(const std::vector<std::string>& image_names,
                                  const FeatureMatchingOptions& options,
                                  const ExtractedFeatures& extracted,
                                  FeatureMatchingResult* result);
  static domain::frame::SparseCamera GenerateCamera(domain::sfm::SfmCameraModel model,
                                                    const ImageSize& size,
                                                    std::size_t camera_index);
  static std::vector<domain::sfm::ViewGraphPair> SelectPairs(
      const std::vector<domain::sfm::ImageFeatures>& features,
      const FeatureMatchingOptions& options);
  static void AppendSequentialPairs(std::size_t image_count, int sequential_overlap,
                                    std::vector<domain::sfm::ViewGraphPair>* pairs);
  static void AppendSimilarPairs(const std::vector<domain::sfm::ImageFeatures>& features,
                                 std::size_t query_period, std::size_t similar_image_count,
                                 std::vector<domain::sfm::ViewGraphPair>* pairs);
  static std::vector<std::size_t> CalculateSequentialOffsets(int sequential_overlap);
  static domain::sfm::ViewGraphPair GeneratePair(std::size_t first_image, std::size_t second_image);
  static bool VerifyPairs(std::shared_ptr<ports::ProgressReporter> progress_reporter,
                          std::stop_token stop_token, FeatureMatchingResult* result);

  static constexpr std::size_t kImagesPerChunk_ = 32;
  static constexpr double kDefaultFocalLengthFactor_ = 1.2;
  static constexpr std::size_t kLoopDetectionPeriod_ = 10;
  static constexpr std::size_t kLoopDetectionImageCount_ = 50;
  static constexpr std::size_t kRetrievalImageCount_ = 100;
  static constexpr float kExtractionEnd_ = 0.4f;
  static constexpr float kMatchingEnd_ = 0.8f;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_FEATURE_MATCHING_FLOW_H_

#include "core/module/reconstruction/pose_solve/feature_matching_flow.h"

#include <algorithm>
#include <cstdint>
#include <set>

#include "core/geometry/image/rgb_image_downsample_calculator_with_area_average.h"
#include "core/geometry/structure_from_motion/similar_image_calculator_with_vlad.h"
#include "core/geometry/structure_from_motion/view_graph_pair_geometry_calculator.h"
#include "core/io/path/text_path_converter.h"
#include "core/module/reconstruction/pose_solve/stage_seconds_recorder.h"
#include "wrapped_external/tbb_include.h"

namespace phase::core::module {

domain::sfm::SfmMatcher FeatureMatchingOptions::matcher() const {
  return matcher_;
}

void FeatureMatchingOptions::set_matcher(domain::sfm::SfmMatcher matcher) {
  matcher_ = matcher;
}

int FeatureMatchingOptions::sequential_overlap() const {
  return sequential_overlap_;
}

void FeatureMatchingOptions::set_sequential_overlap(int sequential_overlap) {
  sequential_overlap_ = sequential_overlap;
}

bool FeatureMatchingOptions::single_camera() const {
  return single_camera_;
}

void FeatureMatchingOptions::set_single_camera(bool single_camera) {
  single_camera_ = single_camera;
}

domain::sfm::SfmCameraModel FeatureMatchingOptions::camera_model() const {
  return camera_model_;
}

void FeatureMatchingOptions::set_camera_model(domain::sfm::SfmCameraModel camera_model) {
  camera_model_ = camera_model;
}

int FeatureMatchingOptions::max_image_size() const {
  return max_image_size_;
}

void FeatureMatchingOptions::set_max_image_size(int max_image_size) {
  max_image_size_ = max_image_size;
}

const domain::sfm::ViewGraph& FeatureMatchingResult::graph() const {
  return graph_;
}

domain::sfm::ViewGraph& FeatureMatchingResult::graph() {
  return graph_;
}

void FeatureMatchingResult::set_graph(const domain::sfm::ViewGraph& graph) {
  graph_ = graph;
}

FeatureMatchingFailure FeatureMatchingResult::failure() const {
  return failure_;
}

void FeatureMatchingResult::set_failure(FeatureMatchingFailure failure) {
  failure_ = failure;
}

const std::filesystem::path& FeatureMatchingResult::failure_path() const {
  return failure_path_;
}

void FeatureMatchingResult::set_failure_path(const std::filesystem::path& failure_path) {
  failure_path_ = failure_path;
}

const std::vector<std::pair<std::string, double>>& FeatureMatchingResult::stage_seconds() const {
  return stage_seconds_;
}

std::vector<std::pair<std::string, double>>& FeatureMatchingResult::stage_seconds() {
  return stage_seconds_;
}

void FeatureMatchingResult::set_stage_seconds(
    const std::vector<std::pair<std::string, double>>& stage_seconds) {
  stage_seconds_ = stage_seconds;
}

bool FeatureMatchingResult::uses_loop_detection() const {
  return uses_loop_detection_;
}

void FeatureMatchingResult::set_uses_loop_detection(bool uses_loop_detection) {
  uses_loop_detection_ = uses_loop_detection;
}

bool FeatureMatchingResult::is_stopped() const {
  return is_stopped_;
}

void FeatureMatchingResult::set_is_stopped(bool is_stopped) {
  is_stopped_ = is_stopped;
}

FeatureMatchingResult FeatureMatchingFlow::Run(
    const SfmImages& images, const std::vector<std::string>& image_names,
    const FeatureMatchingOptions& options, ports::ImageFeatureExtractor& extractor,
    ports::ImageFeatureMatcher& matcher, std::shared_ptr<ports::ProgressReporter> progress_reporter,
    std::stop_token stop_token) {
  FeatureMatchingResult result;
  StageSecondsRecorder stages(result.stage_seconds());
  progress_reporter->Report(0.0f);
  std::optional<ExtractedFeatures> extracted = ExtractFeatures(
      images, image_names, options, extractor,
      progress_reporter->GenerateSubReporter(0.0f, kExtractionEnd_), stop_token, &result);
  if (!extracted.has_value() || !AddImagesAndCameras(image_names, options, *extracted, &result)) {
    return result;
  }
  stages.Finish("feature extraction");
  const std::vector<domain::sfm::ViewGraphPair> pairs = SelectPairs(extracted->features, options);
  result.set_uses_loop_detection(options.matcher() == domain::sfm::SfmMatcher::kSequential);
  stages.Finish("pair selection");
  result.graph().pairs() = matcher.Run(
      extracted->features, pairs,
      progress_reporter->GenerateSubReporter(kExtractionEnd_, kMatchingEnd_), stop_token);
  if (stop_token.stop_requested()) {
    result.set_is_stopped(true);
    return result;
  }
  stages.Finish("feature matching");
  extracted.reset();
  if (!VerifyPairs(progress_reporter->GenerateSubReporter(kMatchingEnd_, 1.0f), stop_token,
                   &result)) {
    return result;
  }
  stages.Finish("geometric verification");
  progress_reporter->Report(1.0f);
  return result;
}

std::optional<FeatureMatchingFlow::ExtractedFeatures> FeatureMatchingFlow::ExtractFeatures(
    const SfmImages& images, const std::vector<std::string>& image_names,
    const FeatureMatchingOptions& options, ports::ImageFeatureExtractor& extractor,
    std::shared_ptr<ports::ProgressReporter> progress_reporter, std::stop_token stop_token,
    FeatureMatchingResult* result) {
  ExtractedFeatures extracted;
  for (std::size_t first = 0; first < image_names.size(); first += kImagesPerChunk_) {
    const std::size_t end = std::min(image_names.size(), first + kImagesPerChunk_);
    const DecodedChunk chunk =
        DecodeChunk(images, image_names, first, end, options.max_image_size());
    for (std::size_t index = 0; index < chunk.images.size(); ++index) {
      if (chunk.is_decoded[index] == 0) {
        result->set_failure(FeatureMatchingFailure::kUnreadableImage);
        result->set_failure_path(io::TextPathConverter::Run(image_names[first + index]));
        return std::nullopt;
      }
    }
    std::vector<domain::sfm::ImageFeatures> features = extractor.Run(
        chunk.images, ports::ImageFeatureExtractor::kDefaultMaxKeypointCount_, stop_token);
    if (stop_token.stop_requested() || features.size() != chunk.images.size()) {
      result->set_is_stopped(true);
      return std::nullopt;
    }
    for (std::size_t index = 0; index < features.size(); ++index) {
      RestoreImageScale(chunk.sizes[index], chunk.images[index], &features[index]);
      extracted.features.push_back(std::move(features[index]));
      extracted.sizes.push_back(chunk.sizes[index]);
    }
    progress_reporter->ReportSteps(end, image_names.size());
  }
  return extracted;
}

FeatureMatchingFlow::DecodedChunk FeatureMatchingFlow::DecodeChunk(
    const SfmImages& images, const std::vector<std::string>& image_names, std::size_t first,
    std::size_t end, int max_image_size) {
  DecodedChunk chunk;
  chunk.images.resize(end - first);
  chunk.sizes.resize(end - first);
  chunk.is_decoded.assign(end - first, 0);
  tbb::parallel_for(std::size_t{0}, end - first,
                    [&images, &image_names, first, max_image_size, &chunk](std::size_t index) {
                      DecodeImage(images, image_names[first + index], max_image_size, index,
                                  &chunk);
                    });
  return chunk;
}

void FeatureMatchingFlow::DecodeImage(const SfmImages& images, const std::string& name,
                                      int max_image_size, std::size_t index, DecodedChunk* chunk) {
  const std::shared_ptr<const domain::frame::RgbImage> decoded = SfmImageReader::Run(images, name);
  if (decoded == nullptr || !decoded->IsValid()) {
    return;
  }
  chunk->sizes[index].width = decoded->width();
  chunk->sizes[index].height = decoded->height();
  const std::shared_ptr<const domain::frame::RgbImage> limited =
      max_image_size > 0
          ? geometry::RgbImageDownsampleCalculatorWithAreaAverage::Run(decoded, max_image_size)
          : decoded;
  chunk->images[index] = *limited;
  chunk->is_decoded[index] = 1;
}

void FeatureMatchingFlow::RestoreImageScale(const ImageSize& size,
                                            const domain::frame::RgbImage& extracted,
                                            domain::sfm::ImageFeatures* features) {
  if (extracted.width() == size.width && extracted.height() == size.height) {
    return;
  }
  const float scale_x = static_cast<float>(size.width) / static_cast<float>(extracted.width());
  const float scale_y = static_cast<float>(size.height) / static_cast<float>(extracted.height());
  domain::sfm::ImageFeatures::Keypoints& keypoints = features->keypoints();
  keypoints.col(domain::sfm::ImageFeatures::kPositionXColumn_) *= scale_x;
  keypoints.col(domain::sfm::ImageFeatures::kPositionYColumn_) *= scale_y;
  keypoints.col(domain::sfm::ImageFeatures::kScaleColumn_) *= 0.5f * (scale_x + scale_y);
}

bool FeatureMatchingFlow::AddImagesAndCameras(const std::vector<std::string>& image_names,
                                              const FeatureMatchingOptions& options,
                                              const ExtractedFeatures& extracted,
                                              FeatureMatchingResult* result) {
  domain::sfm::ViewGraph& graph = result->graph();
  graph.images().resize(image_names.size());
  for (std::size_t image = 0; image < image_names.size(); ++image) {
    const ImageSize& size = extracted.sizes[image];
    if (options.single_camera() && image > 0 &&
        (size.width != extracted.sizes[0].width || size.height != extracted.sizes[0].height)) {
      result->set_failure(FeatureMatchingFailure::kImageSizeMismatch);
      result->set_failure_path(io::TextPathConverter::Run(image_names[image]));
      return false;
    }
    if (!options.single_camera() || image == 0) {
      graph.cameras().push_back(
          GenerateCamera(options.camera_model(), size, graph.cameras().size()));
      graph.camera_has_prior_focal_length().push_back(0);
    }
    domain::sfm::ViewGraphImage& graph_image = graph.images()[image];
    graph_image.set_image_id(static_cast<std::uint32_t>(image + 1));
    graph_image.set_name(image_names[image]);
    graph_image.set_camera_index(graph.cameras().size() - 1);
    graph_image.keypoints() = extracted.features[image].keypoints().leftCols<2>();
  }
  return true;
}

domain::frame::SparseCamera FeatureMatchingFlow::GenerateCamera(domain::sfm::SfmCameraModel model,
                                                                const ImageSize& size,
                                                                std::size_t camera_index) {
  const double focal_length =
      kDefaultFocalLengthFactor_ * static_cast<double>(std::max(size.width, size.height));
  const double center_x = 0.5 * static_cast<double>(size.width);
  const double center_y = 0.5 * static_cast<double>(size.height);
  domain::frame::SparseCamera camera;
  camera.set_camera_id(static_cast<std::uint32_t>(camera_index + 1));
  camera.set_width(static_cast<std::uint64_t>(size.width));
  camera.set_height(static_cast<std::uint64_t>(size.height));
  switch (model) {
    case domain::sfm::SfmCameraModel::kSimpleRadial:
      camera.set_model(domain::frame::SparseCameraModel::kSimpleRadial);
      camera.set_params({focal_length, center_x, center_y, 0.0});
      break;
    case domain::sfm::SfmCameraModel::kPinhole:
      camera.set_model(domain::frame::SparseCameraModel::kPinhole);
      camera.set_params({focal_length, focal_length, center_x, center_y});
      break;
    case domain::sfm::SfmCameraModel::kOpencv:
      camera.set_model(domain::frame::SparseCameraModel::kOpencv);
      camera.set_params({focal_length, focal_length, center_x, center_y, 0.0, 0.0, 0.0, 0.0});
      break;
  }
  return camera;
}

std::vector<domain::sfm::ViewGraphPair> FeatureMatchingFlow::SelectPairs(
    const std::vector<domain::sfm::ImageFeatures>& features,
    const FeatureMatchingOptions& options) {
  std::vector<domain::sfm::ViewGraphPair> pairs;
  switch (options.matcher()) {
    case domain::sfm::SfmMatcher::kSequential:
      AppendSequentialPairs(features.size(), options.sequential_overlap(), &pairs);
      AppendSimilarPairs(features, kLoopDetectionPeriod_, kLoopDetectionImageCount_, &pairs);
      break;
    case domain::sfm::SfmMatcher::kVocabTree:
      AppendSimilarPairs(features, 1, kRetrievalImageCount_, &pairs);
      break;
    case domain::sfm::SfmMatcher::kExhaustive:
      for (std::size_t first = 0; first < features.size(); ++first) {
        for (std::size_t second = first + 1; second < features.size(); ++second) {
          pairs.push_back(GeneratePair(first, second));
        }
      }
      break;
  }
  return pairs;
}

void FeatureMatchingFlow::AppendSequentialPairs(std::size_t image_count, int sequential_overlap,
                                                std::vector<domain::sfm::ViewGraphPair>* pairs) {
  const std::vector<std::size_t> offsets = CalculateSequentialOffsets(sequential_overlap);
  for (std::size_t first = 0; first < image_count; ++first) {
    for (const std::size_t offset : offsets) {
      if (first + offset < image_count) {
        pairs->push_back(GeneratePair(first, first + offset));
      }
    }
  }
}

void FeatureMatchingFlow::AppendSimilarPairs(
    const std::vector<domain::sfm::ImageFeatures>& features, std::size_t query_period,
    std::size_t similar_image_count, std::vector<domain::sfm::ViewGraphPair>* pairs) {
  std::vector<std::size_t> query_images;
  for (std::size_t image = 0; image < features.size(); image += query_period) {
    query_images.push_back(image);
  }
  const std::vector<std::vector<std::size_t>> similar_images =
      geometry::SimilarImageCalculatorWithVlad::Run(features, query_images, similar_image_count);
  std::set<std::pair<std::size_t, std::size_t>> known_pairs;
  for (const auto& pair : *pairs) {
    known_pairs.emplace(pair.first_image(), pair.second_image());
  }
  for (std::size_t query = 0; query < query_images.size(); ++query) {
    for (const std::size_t similar_image : similar_images[query]) {
      const std::pair<std::size_t, std::size_t> candidate =
          std::minmax(query_images[query], similar_image);
      if (known_pairs.insert(candidate).second) {
        pairs->push_back(GeneratePair(candidate.first, candidate.second));
      }
    }
  }
}

std::vector<std::size_t> FeatureMatchingFlow::CalculateSequentialOffsets(int sequential_overlap) {
  const int overlap = std::max(sequential_overlap, kMinSequentialOverlap_);
  std::vector<std::size_t> offsets;
  for (int step = 1; step <= overlap; ++step) {
    offsets.push_back(static_cast<std::size_t>(step));
  }
  for (int power = 0; power < overlap; ++power) {
    offsets.push_back(std::size_t{1} << power);
  }
  std::sort(offsets.begin(), offsets.end());
  offsets.erase(std::unique(offsets.begin(), offsets.end()), offsets.end());
  return offsets;
}

domain::sfm::ViewGraphPair FeatureMatchingFlow::GeneratePair(std::size_t first_image,
                                                             std::size_t second_image) {
  domain::sfm::ViewGraphPair pair;
  pair.set_first_image(first_image);
  pair.set_second_image(second_image);
  return pair;
}

bool FeatureMatchingFlow::VerifyPairs(std::shared_ptr<ports::ProgressReporter> progress_reporter,
                                      std::stop_token stop_token, FeatureMatchingResult* result) {
  const domain::sfm::ViewGraph& graph = result->graph();
  const std::size_t pair_count = graph.pairs().size();
  std::vector<domain::sfm::ViewGraphPair> verified;
  verified.reserve(pair_count);
  for (std::size_t first = 0; first < pair_count; first += kPairsPerVerification_) {
    if (stop_token.stop_requested()) {
      result->set_is_stopped(true);
      return false;
    }
    std::vector<domain::sfm::ViewGraphPair> pairs =
        geometry::ViewGraphPairGeometryCalculator::Run(graph, first, kPairsPerVerification_);
    for (domain::sfm::ViewGraphPair& pair : pairs) {
      verified.push_back(std::move(pair));
    }
    progress_reporter->ReportSteps(verified.size(), pair_count);
  }
  result->graph().pairs() = std::move(verified);
  return true;
}

}  // namespace phase::core::module

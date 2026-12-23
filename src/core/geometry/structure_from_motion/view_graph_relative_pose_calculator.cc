#include "core/geometry/structure_from_motion/view_graph_relative_pose_calculator.h"

#include <cstdint>
#include <optional>

#include "core/geometry/structure_from_motion/normalized_keypoint_calculator.h"
#include "core/geometry/structure_from_motion/relative_pose_calculator_with_ransac.h"
#include "core/geometry/structure_from_motion/view_graph_pair_inlier_calculator.h"
#include "wrapped_external/tbb_include.h"

namespace phase::core::geometry {

std::vector<domain::sfm::ViewGraphPair> ViewGraphRelativePoseCalculator::Run(
    const domain::sfm::ViewGraph& graph) {
  const std::vector<Points> normalized = NormalizeKeypoints(graph);
  const std::vector<domain::sfm::ViewGraphPair>& pairs = graph.pairs();
  std::vector<domain::sfm::ViewGraphPair> estimated(pairs.size());
  tbb::parallel_for(
      tbb::blocked_range<std::size_t>(0, pairs.size(), kPairsPerTask_),
      [&normalized, &pairs, &estimated](const tbb::blocked_range<std::size_t>& range) {
        for (std::size_t pair = range.begin(); pair < range.end(); ++pair) {
          estimated[pair] = EstimatePair(pairs[pair], normalized, pair);
        }
      });
  return estimated;
}

std::vector<ViewGraphRelativePoseCalculator::Points>
ViewGraphRelativePoseCalculator::NormalizeKeypoints(const domain::sfm::ViewGraph& graph) {
  const std::vector<domain::sfm::ViewGraphImage>& images = graph.images();
  const std::vector<domain::frame::SparseCamera>& cameras = graph.cameras();
  std::vector<Points> normalized(images.size());
  tbb::parallel_for(tbb::blocked_range<std::size_t>(0, images.size(), kImagesPerTask_),
                    [&images, &cameras, &normalized](const tbb::blocked_range<std::size_t>& range) {
                      for (std::size_t image = range.begin(); image < range.end(); ++image) {
                        std::optional<Points> points = NormalizedKeypointCalculator::Run(
                            cameras[images[image].camera_index()], images[image].keypoints());
                        if (points) {
                          normalized[image] = std::move(*points);
                        }
                      }
                    });
  return normalized;
}

domain::sfm::ViewGraphPair ViewGraphRelativePoseCalculator::EstimatePair(
    const domain::sfm::ViewGraphPair& pair, const std::vector<Points>& normalized,
    std::size_t pair_index) {
  if (!IsEstimable(pair, normalized)) {
    return CopyAsInvalid(pair);
  }
  const Eigen::Matrix<Eigen::Index, Eigen::Dynamic, 1> first_rows =
      pair.matches().col(0).cast<Eigen::Index>();
  const Eigen::Matrix<Eigen::Index, Eigen::Dynamic, 1> second_rows =
      pair.matches().col(1).cast<Eigen::Index>();
  const Points first_points = normalized[pair.first_image()](first_rows, Eigen::all);
  const Points second_points = normalized[pair.second_image()](second_rows, Eigen::all);
  const std::optional<RelativePose> pose = RelativePoseCalculatorWithRansac::Run(
      first_points, second_points, static_cast<std::uint32_t>(pair_index));
  if (!pose || pose->inlier_count() < kMinInlierCount_ ||
      static_cast<double>(pose->inlier_count()) <
          kMinInlierRatio_ * static_cast<double>(pair.MatchCount())) {
    return CopyAsInvalid(pair);
  }
  domain::sfm::ViewGraphPair estimated =
      ViewGraphPairInlierCalculator::Run(pair, pose->is_inlier());
  estimated.set_rotation_second_from_first(pose->rotation_second_from_first());
  estimated.set_translation_second_from_first(pose->translation_second_from_first());
  return estimated;
}

bool ViewGraphRelativePoseCalculator::IsEstimable(const domain::sfm::ViewGraphPair& pair,
                                                  const std::vector<Points>& normalized) {
  return pair.is_valid() && IsUsableConfiguration(pair.configuration()) &&
         pair.MatchCount() >= kMinInlierCount_ && normalized[pair.first_image()].rows() != 0 &&
         normalized[pair.second_image()].rows() != 0;
}

bool ViewGraphRelativePoseCalculator::IsUsableConfiguration(
    domain::sfm::TwoViewConfiguration configuration) {
  switch (configuration) {
    case domain::sfm::TwoViewConfiguration::kCalibrated:
    case domain::sfm::TwoViewConfiguration::kUncalibrated:
    case domain::sfm::TwoViewConfiguration::kPlanar:
    case domain::sfm::TwoViewConfiguration::kPanoramic:
    case domain::sfm::TwoViewConfiguration::kPlanarOrPanoramic:
      return true;
    default:
      return false;
  }
}

domain::sfm::ViewGraphPair ViewGraphRelativePoseCalculator::CopyAsInvalid(
    const domain::sfm::ViewGraphPair& pair) {
  domain::sfm::ViewGraphPair invalid = pair;
  invalid.set_is_valid(false);
  return invalid;
}

}  // namespace phase::core::geometry

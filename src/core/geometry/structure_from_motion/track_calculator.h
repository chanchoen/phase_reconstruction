#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TRACK_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TRACK_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "domain/sfm/track_set.h"
#include "domain/sfm/view_graph.h"

namespace phase::core::geometry {

class TrackCalculator {
 public:
  static domain::sfm::TrackSet Run(const domain::sfm::ViewGraph& graph,
                                   const std::vector<std::uint8_t>& is_valid_pair,
                                   const std::vector<std::uint8_t>& is_registered);

 private:
  struct FeatureGraph {
    std::vector<std::uint32_t> first_feature_of_image;
    std::vector<std::uint32_t> roots;
    std::vector<std::uint32_t> match_counts;
  };

  struct Member {
    std::uint32_t root = 0;
    std::uint32_t image = 0;
    std::uint32_t feature = 0;
    std::uint32_t match_count = 0;
  };

  static FeatureGraph ConnectMatches(const domain::sfm::ViewGraph& graph,
                                     const std::vector<std::uint8_t>& is_valid_pair,
                                     const std::vector<std::uint8_t>& is_registered);
  static std::vector<std::uint32_t> CalculateFirstFeatures(const domain::sfm::ViewGraph& graph);
  static bool IsUsedPair(const domain::sfm::ViewGraphPair& pair, std::uint8_t is_valid,
                         const std::vector<std::uint8_t>& is_registered);
  static std::vector<Member> CollectMembers(const domain::sfm::ViewGraph& graph,
                                            const FeatureGraph& features);
  static domain::sfm::TrackSet GroupTracks(const domain::sfm::ViewGraph& graph,
                                           const std::vector<Member>& members);
  static std::optional<std::vector<Member>> SelectObservations(const domain::sfm::ViewGraph& graph,
                                                               const std::vector<Member>& members,
                                                               std::size_t begin, std::size_t end);
  static void AppendTrack(const std::vector<Member>& observations, domain::sfm::TrackSet* tracks);
  static Eigen::Matrix<float, Eigen::Dynamic, 2> CalculatePositions(
      const domain::sfm::ViewGraph& graph, const domain::sfm::TrackSet& tracks);

  static constexpr float kMaxInconsistencyPixels_ = 10.0f;
  static constexpr std::size_t kMinTrackLength_ = 3;
  static constexpr std::size_t kMaxTrackLength_ = 200;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TRACK_CALCULATOR_H_

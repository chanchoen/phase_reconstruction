#include "core/geometry/structure_from_motion/track_calculator.h"

#include <algorithm>

#include "core/geometry/clustering/disjoint_set_calculator.h"

namespace phase::core::geometry {

domain::sfm::TrackSet TrackCalculator::Run(const domain::sfm::ViewGraph& graph,
                                           const std::vector<std::uint8_t>& is_valid_pair,
                                           const std::vector<std::uint8_t>& is_registered) {
  const FeatureGraph features = ConnectMatches(graph, is_valid_pair, is_registered);
  domain::sfm::TrackSet tracks = GroupTracks(graph, CollectMembers(graph, features));
  tracks.positions() = CalculatePositions(graph, tracks);
  return tracks;
}

TrackCalculator::FeatureGraph TrackCalculator::ConnectMatches(
    const domain::sfm::ViewGraph& graph, const std::vector<std::uint8_t>& is_valid_pair,
    const std::vector<std::uint8_t>& is_registered) {
  FeatureGraph features;
  features.first_feature_of_image = CalculateFirstFeatures(graph);
  const std::uint32_t feature_count = features.first_feature_of_image.back();
  features.match_counts.assign(feature_count, 0);
  const std::vector<domain::sfm::ViewGraphPair>& pairs = graph.pairs();
  Eigen::Index match_count = 0;
  for (std::size_t pair = 0; pair < pairs.size(); ++pair) {
    if (IsUsedPair(pairs[pair], is_valid_pair[pair], is_registered)) {
      match_count += pairs[pair].matches().rows();
    }
  }
  DisjointSetCalculator::Pairs feature_pairs(match_count, 2);
  Eigen::Index row = 0;
  for (std::size_t pair = 0; pair < pairs.size(); ++pair) {
    if (!IsUsedPair(pairs[pair], is_valid_pair[pair], is_registered)) {
      continue;
    }
    const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>& matches = pairs[pair].matches();
    for (Eigen::Index match = 0; match < matches.rows(); ++match, ++row) {
      const std::uint32_t first =
          features.first_feature_of_image[pairs[pair].first_image()] + matches(match, 0);
      const std::uint32_t second =
          features.first_feature_of_image[pairs[pair].second_image()] + matches(match, 1);
      ++features.match_counts[first];
      ++features.match_counts[second];
      feature_pairs(row, 0) = first;
      feature_pairs(row, 1) = second;
    }
  }
  features.roots = DisjointSetCalculator::Run(feature_count, feature_pairs).roots();
  return features;
}

std::vector<std::uint32_t> TrackCalculator::CalculateFirstFeatures(
    const domain::sfm::ViewGraph& graph) {
  std::vector<std::uint32_t> first_feature_of_image;
  first_feature_of_image.reserve(graph.images().size() + 1);
  std::uint32_t feature_count = 0;
  for (const auto& image : graph.images()) {
    first_feature_of_image.push_back(feature_count);
    feature_count += static_cast<std::uint32_t>(image.keypoints().rows());
  }
  first_feature_of_image.push_back(feature_count);
  return first_feature_of_image;
}

bool TrackCalculator::IsUsedPair(const domain::sfm::ViewGraphPair& pair, std::uint8_t is_valid,
                                 const std::vector<std::uint8_t>& is_registered) {
  return is_valid != 0 && is_registered[pair.first_image()] != 0 &&
         is_registered[pair.second_image()] != 0;
}

std::vector<TrackCalculator::Member> TrackCalculator::CollectMembers(
    const domain::sfm::ViewGraph& graph, const FeatureGraph& features) {
  std::vector<Member> members;
  for (std::size_t image = 0; image < graph.images().size(); ++image) {
    for (std::uint32_t feature = features.first_feature_of_image[image];
         feature < features.first_feature_of_image[image + 1]; ++feature) {
      if (features.match_counts[feature] == 0) {
        continue;
      }
      Member member;
      member.root = features.roots[feature];
      member.image = static_cast<std::uint32_t>(image);
      member.feature = feature - features.first_feature_of_image[image];
      member.match_count = features.match_counts[feature];
      members.push_back(member);
    }
  }
  std::stable_sort(members.begin(), members.end(), [](const Member& first, const Member& second) {
    return first.root < second.root;
  });
  return members;
}

domain::sfm::TrackSet TrackCalculator::GroupTracks(const domain::sfm::ViewGraph& graph,
                                                   const std::vector<Member>& members) {
  domain::sfm::TrackSet tracks;
  tracks.track_offsets().push_back(0);
  std::size_t begin = 0;
  while (begin < members.size()) {
    std::size_t end = begin + 1;
    while (end < members.size() && members[end].root == members[begin].root) {
      ++end;
    }
    const std::optional<std::vector<Member>> observations =
        SelectObservations(graph, members, begin, end);
    if (observations) {
      AppendTrack(*observations, &tracks);
    }
    begin = end;
  }
  return tracks;
}

std::optional<std::vector<TrackCalculator::Member>> TrackCalculator::SelectObservations(
    const domain::sfm::ViewGraph& graph, const std::vector<Member>& members, std::size_t begin,
    std::size_t end) {
  std::vector<Member> observations;
  for (std::size_t index = begin; index < end; ++index) {
    const Member& member = members[index];
    if (observations.empty() || observations.back().image != member.image) {
      observations.push_back(member);
      continue;
    }
    Member& kept = observations.back();
    const Eigen::Matrix<float, Eigen::Dynamic, 2>& keypoints =
        graph.images()[member.image].keypoints();
    if ((keypoints.row(kept.feature) - keypoints.row(member.feature)).norm() >
        kMaxInconsistencyPixels_) {
      return std::nullopt;
    }
    if (member.match_count > kept.match_count) {
      kept = member;
    }
  }
  if (observations.size() < kMinTrackLength_ || observations.size() > kMaxTrackLength_) {
    return std::nullopt;
  }
  return observations;
}

void TrackCalculator::AppendTrack(const std::vector<Member>& observations,
                                  domain::sfm::TrackSet* tracks) {
  for (const auto& observation : observations) {
    tracks->image_indices().push_back(observation.image);
    tracks->feature_indices().push_back(observation.feature);
  }
  tracks->track_offsets().push_back(static_cast<std::uint32_t>(tracks->image_indices().size()));
}

Eigen::Matrix<float, Eigen::Dynamic, 2> TrackCalculator::CalculatePositions(
    const domain::sfm::ViewGraph& graph, const domain::sfm::TrackSet& tracks) {
  const std::vector<std::uint32_t>& image_indices = tracks.image_indices();
  Eigen::Matrix<float, Eigen::Dynamic, 2> positions(static_cast<Eigen::Index>(image_indices.size()),
                                                    2);
  for (std::size_t observation = 0; observation < image_indices.size(); ++observation) {
    positions.row(static_cast<Eigen::Index>(observation)) =
        graph.images()[image_indices[observation]].keypoints().row(
            tracks.feature_indices()[observation]);
  }
  return positions;
}

}  // namespace phase::core::geometry

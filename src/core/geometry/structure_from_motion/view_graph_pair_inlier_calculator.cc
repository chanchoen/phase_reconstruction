#include "core/geometry/structure_from_motion/view_graph_pair_inlier_calculator.h"

#include <algorithm>
#include <cstddef>

namespace phase::core::geometry {

domain::sfm::ViewGraphPair ViewGraphPairInlierCalculator::Run(
    const domain::sfm::ViewGraphPair& pair, const std::vector<std::uint8_t>& is_inlier) {
  domain::sfm::ViewGraphPair inlier_pair;
  inlier_pair.set_first_image(pair.first_image());
  inlier_pair.set_second_image(pair.second_image());
  inlier_pair.set_configuration(pair.configuration());
  inlier_pair.set_fundamental(pair.fundamental());
  inlier_pair.set_essential(pair.essential());
  inlier_pair.set_homography(pair.homography());
  inlier_pair.set_rotation_second_from_first(pair.rotation_second_from_first());
  inlier_pair.set_translation_second_from_first(pair.translation_second_from_first());
  inlier_pair.set_is_valid(pair.is_valid());
  inlier_pair.matches() = SelectInlierMatches(pair.matches(), is_inlier);
  return inlier_pair;
}

Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2> ViewGraphPairInlierCalculator::SelectInlierMatches(
    const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>& matches,
    const std::vector<std::uint8_t>& is_inlier) {
  Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2> inlier_matches(
      static_cast<Eigen::Index>(std::count(is_inlier.begin(), is_inlier.end(), 1)), 2);
  Eigen::Index inlier = 0;
  for (Eigen::Index match = 0; match < matches.rows(); ++match) {
    if (is_inlier[static_cast<std::size_t>(match)] != 0) {
      inlier_matches.row(inlier) = matches.row(match);
      ++inlier;
    }
  }
  return inlier_matches;
}

}  // namespace phase::core::geometry

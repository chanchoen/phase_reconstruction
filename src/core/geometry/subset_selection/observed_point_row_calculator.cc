#include "core/geometry/subset_selection/observed_point_row_calculator.h"

namespace phase::core::geometry {

std::vector<std::vector<Eigen::Index>> ObservedPointRowCalculator::Run(
    const domain::frame::SparseModel& model, const std::vector<std::string>& view_image_names) {
  if (!model.HasTrackImageIds()) {
    return std::vector<std::vector<Eigen::Index>>();
  }
  const std::unordered_map<std::uint32_t, std::size_t> view_of_image_id =
      CalculateViewOfImageId(model, view_image_names);
  std::vector<std::vector<Eigen::Index>> rows(view_image_names.size());
  const Eigen::VectorXi& track_lengths = model.point_track_lengths();
  const std::vector<std::uint32_t>& track_image_ids = model.point_track_image_ids();
  std::size_t observation = 0;
  for (Eigen::Index row = 0; row < track_lengths.size(); ++row) {
    const std::size_t track_end = observation + static_cast<std::size_t>(track_lengths(row));
    for (; observation < track_end; ++observation) {
      const auto view = view_of_image_id.find(track_image_ids[observation]);
      if (view != view_of_image_id.end() &&
          (rows[view->second].empty() || rows[view->second].back() != row)) {
        rows[view->second].push_back(row);
      }
    }
  }
  return rows;
}

std::unordered_map<std::uint32_t, std::size_t> ObservedPointRowCalculator::CalculateViewOfImageId(
    const domain::frame::SparseModel& model, const std::vector<std::string>& view_image_names) {
  std::unordered_map<std::string, std::size_t> view_of_name;
  for (std::size_t view = 0; view < view_image_names.size(); ++view) {
    view_of_name.emplace(view_image_names[view], view);
  }
  std::unordered_map<std::uint32_t, std::size_t> view_of_image_id;
  for (const auto& image : model.images()) {
    const auto view = view_of_name.find(image.name());
    if (view != view_of_name.end()) {
      view_of_image_id.emplace(image.image_id(), view->second);
    }
  }
  return view_of_image_id;
}

}  // namespace phase::core::geometry

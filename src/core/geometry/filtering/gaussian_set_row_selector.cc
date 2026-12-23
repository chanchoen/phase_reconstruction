#include "core/geometry/filtering/gaussian_set_row_selector.h"

#include <cstddef>
#include <stdexcept>

namespace phase::core::geometry {

domain::splat::GaussianSet GaussianSetRowSelector::Select(
    const domain::splat::GaussianSet& gaussians, const std::vector<Eigen::Index>& rows) {
  if (!gaussians.IsValid()) {
    throw std::invalid_argument("The Gaussian set is malformed.");
  }
  const Eigen::Index count = static_cast<Eigen::Index>(rows.size());
  domain::splat::GaussianSet selected =
      CreateSet(gaussians.sh_degree(), count, gaussians.sh_coefficients().cols());
  for (Eigen::Index index = 0; index < count; ++index) {
    const Eigen::Index row = rows[static_cast<std::size_t>(index)];
    if (row < 0 || row >= gaussians.size()) {
      throw std::invalid_argument("A selected row is out of range.");
    }
    CopyRange(gaussians, {row, 1}, index, &selected);
  }
  return selected;
}

domain::splat::GaussianSet GaussianSetRowSelector::SelectInstance(
    const domain::splat::GaussianSetInstance& instance) {
  if (instance.source() == nullptr || instance.rows() == nullptr) {
    throw std::invalid_argument("The Gaussian set instance has no source or no rows.");
  }
  return Select(*instance.source(),
                std::vector<Eigen::Index>(instance.rows()->begin(), instance.rows()->end()));
}

std::shared_ptr<const domain::splat::GaussianSet> GaussianSetRowSelector::SelectShared(
    const std::shared_ptr<const domain::splat::GaussianSet>& gaussians,
    const std::shared_ptr<const std::vector<int>>& rows) {
  if (gaussians == nullptr || rows == nullptr) {
    return gaussians;
  }
  return std::make_shared<const domain::splat::GaussianSet>(
      Select(*gaussians, std::vector<Eigen::Index>(rows->begin(), rows->end())));
}

std::vector<Eigen::Index> GaussianSetRowSelector::RowsInsideRegion(
    const domain::splat::GaussianSet& gaussians, const domain::geometry::RegionOfInterest& region) {
  return RowsOnSide(gaussians, region, RegionSide::kInside);
}

std::vector<Eigen::Index> GaussianSetRowSelector::RowsOutsideRegion(
    const domain::splat::GaussianSet& gaussians, const domain::geometry::RegionOfInterest& region) {
  return RowsOnSide(gaussians, region, RegionSide::kOutside);
}

std::vector<Eigen::Index> GaussianSetRowSelector::RowsOnSide(
    const domain::splat::GaussianSet& gaussians, const domain::geometry::RegionOfInterest& region,
    RegionSide side) {
  const bool is_inside = side == RegionSide::kInside;
  std::vector<Eigen::Index> rows;
  for (Eigen::Index row = 0; row < gaussians.size(); ++row) {
    const Eigen::Vector3f center = gaussians.positions().row(row).transpose();
    if (region.Contains(center) == is_inside) {
      rows.push_back(row);
    }
  }
  return rows;
}

domain::splat::GaussianSet GaussianSetRowSelector::Concatenate(
    const std::vector<const domain::splat::GaussianSet*>& sets) {
  ValidateConcatenation(sets);
  Eigen::Index count = 0;
  for (const auto* set : sets) {
    count += set->size();
  }
  domain::splat::GaussianSet merged =
      CreateSet(sets.front()->sh_degree(), count, sets.front()->sh_coefficients().cols());
  Eigen::Index offset = 0;
  for (const auto* set : sets) {
    CopyRange(*set, {0, set->size()}, offset, &merged);
    offset += set->size();
  }
  return merged;
}

void GaussianSetRowSelector::ValidateConcatenation(
    const std::vector<const domain::splat::GaussianSet*>& sets) {
  if (sets.empty()) {
    throw std::invalid_argument("There is no Gaussian set to concatenate.");
  }
  for (const auto* set : sets) {
    if (set == nullptr || !set->IsValid()) {
      throw std::invalid_argument("A Gaussian set is malformed.");
    }
    if (set->sh_degree() != sets.front()->sh_degree()) {
      throw std::invalid_argument("The Gaussian sets have different SH degrees.");
    }
  }
}

domain::splat::GaussianSet GaussianSetRowSelector::CreateSet(int sh_degree, Eigen::Index count,
                                                             Eigen::Index sh_columns) {
  domain::splat::GaussianSet created;
  created.set_sh_degree(sh_degree);
  created.positions().resize(count, 3);
  created.log_scales().resize(count, 3);
  created.rotations().resize(count, domain::splat::GaussianSet::kRotationColumnCount_);
  created.logit_opacities().resize(count);
  created.sh_coefficients().resize(count, sh_columns);
  return created;
}

void GaussianSetRowSelector::CopyRange(const domain::splat::GaussianSet& source, RowRange range,
                                       Eigen::Index destination_row,
                                       domain::splat::GaussianSet* destination) {
  destination->positions().middleRows(destination_row, range.count) =
      source.positions().middleRows(range.first, range.count);
  destination->log_scales().middleRows(destination_row, range.count) =
      source.log_scales().middleRows(range.first, range.count);
  destination->rotations().middleRows(destination_row, range.count) =
      source.rotations().middleRows(range.first, range.count);
  destination->logit_opacities().segment(destination_row, range.count) =
      source.logit_opacities().segment(range.first, range.count);
  destination->sh_coefficients().middleRows(destination_row, range.count) =
      source.sh_coefficients().middleRows(range.first, range.count);
}

}  // namespace phase::core::geometry

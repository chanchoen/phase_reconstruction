#ifndef CORE_GEOMETRY_FILTERING_GAUSSIAN_SET_ROW_SELECTOR_H_
#define CORE_GEOMETRY_FILTERING_GAUSSIAN_SET_ROW_SELECTOR_H_

#include <memory>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/geometry/region_of_interest.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_instance.h"

namespace phase::core::geometry {

class GaussianSetRowSelector {
 public:
  static domain::splat::GaussianSet Select(const domain::splat::GaussianSet& gaussians,
                                           const std::vector<Eigen::Index>& rows);
  static domain::splat::GaussianSet SelectInstance(
      const domain::splat::GaussianSetInstance& instance);
  static std::shared_ptr<const domain::splat::GaussianSet> SelectShared(
      const std::shared_ptr<const domain::splat::GaussianSet>& gaussians,
      const std::shared_ptr<const std::vector<int>>& rows);
  static std::vector<Eigen::Index> RowsInsideRegion(
      const domain::splat::GaussianSet& gaussians,
      const domain::geometry::RegionOfInterest& region);
  static std::vector<Eigen::Index> RowsOutsideRegion(
      const domain::splat::GaussianSet& gaussians,
      const domain::geometry::RegionOfInterest& region);
  static domain::splat::GaussianSet Concatenate(
      const std::vector<const domain::splat::GaussianSet*>& sets);

 private:
  enum class RegionSide { kInside, kOutside };

  struct RowRange {
    Eigen::Index first = 0;
    Eigen::Index count = 0;
  };

  static std::vector<Eigen::Index> RowsOnSide(const domain::splat::GaussianSet& gaussians,
                                              const domain::geometry::RegionOfInterest& region,
                                              RegionSide side);
  static void ValidateConcatenation(const std::vector<const domain::splat::GaussianSet*>& sets);
  static domain::splat::GaussianSet CreateSet(int sh_degree, Eigen::Index count,
                                              Eigen::Index sh_columns);
  static void CopyRange(const domain::splat::GaussianSet& source, RowRange range,
                        Eigen::Index destination_row, domain::splat::GaussianSet* destination);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_FILTERING_GAUSSIAN_SET_ROW_SELECTOR_H_

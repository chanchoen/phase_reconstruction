#ifndef CORE_GEOMETRY_SUBSET_SELECTION_HOLDOUT_VIEW_SPLITTER_H_
#define CORE_GEOMETRY_SUBSET_SELECTION_HOLDOUT_VIEW_SPLITTER_H_

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "core/geometry/subset_selection/holdout_split_calculator.h"

namespace phase::core::geometry {

class HoldoutViewSplit {
 public:
  const std::vector<std::size_t>& optimization_indices() const;
  std::vector<std::size_t>& optimization_indices();
  void set_optimization_indices(const std::vector<std::size_t>& optimization_indices);
  const std::vector<std::size_t>& holdout_indices() const;
  std::vector<std::size_t>& holdout_indices();
  void set_holdout_indices(const std::vector<std::size_t>& holdout_indices);
  const std::optional<HoldoutSplit>& name_split() const;
  std::optional<HoldoutSplit>& name_split();
  void set_name_split(const std::optional<HoldoutSplit>& name_split);
  const HoldoutSelection& selection() const;
  HoldoutSelection& selection();
  void set_selection(const HoldoutSelection& selection);

 private:
  std::vector<std::size_t> optimization_indices_;
  std::vector<std::size_t> holdout_indices_;
  std::optional<HoldoutSplit> name_split_;
  HoldoutSelection selection_;
};

class HoldoutViewSplitter {
 public:
  static HoldoutViewSplit Run(const std::vector<std::string>& image_names, std::size_t view_count,
                              int every_nth);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SUBSET_SELECTION_HOLDOUT_VIEW_SPLITTER_H_

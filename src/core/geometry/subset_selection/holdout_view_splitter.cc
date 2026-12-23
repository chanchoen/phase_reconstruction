#include "core/geometry/subset_selection/holdout_view_splitter.h"

#include <map>

namespace phase::core::geometry {

const std::vector<std::size_t>& HoldoutViewSplit::optimization_indices() const {
  return optimization_indices_;
}

std::vector<std::size_t>& HoldoutViewSplit::optimization_indices() {
  return optimization_indices_;
}

void HoldoutViewSplit::set_optimization_indices(
    const std::vector<std::size_t>& optimization_indices) {
  optimization_indices_ = optimization_indices;
}

const std::vector<std::size_t>& HoldoutViewSplit::holdout_indices() const {
  return holdout_indices_;
}

std::vector<std::size_t>& HoldoutViewSplit::holdout_indices() {
  return holdout_indices_;
}

void HoldoutViewSplit::set_holdout_indices(const std::vector<std::size_t>& holdout_indices) {
  holdout_indices_ = holdout_indices;
}

const std::optional<HoldoutSplit>& HoldoutViewSplit::name_split() const {
  return name_split_;
}

std::optional<HoldoutSplit>& HoldoutViewSplit::name_split() {
  return name_split_;
}

void HoldoutViewSplit::set_name_split(const std::optional<HoldoutSplit>& name_split) {
  name_split_ = name_split;
}

const HoldoutSelection& HoldoutViewSplit::selection() const {
  return selection_;
}

HoldoutSelection& HoldoutViewSplit::selection() {
  return selection_;
}

void HoldoutViewSplit::set_selection(const HoldoutSelection& selection) {
  selection_ = selection;
}

HoldoutViewSplit HoldoutViewSplitter::Run(const std::vector<std::string>& image_names,
                                          std::size_t view_count, int every_nth) {
  HoldoutViewSplit split;
  std::vector<std::size_t>& optimization_indices = split.optimization_indices();
  if (every_nth < 2 || image_names.size() != view_count ||
      view_count < static_cast<std::size_t>(every_nth)) {
    for (std::size_t index = 0; index < view_count; ++index) {
      optimization_indices.push_back(index);
    }
    return split;
  }
  HoldoutSelection& selection = split.selection();
  selection.set_kind(HoldoutRuleKind::kEveryNth);
  selection.set_every_nth(every_nth);
  std::optional<HoldoutSplit>& name_split = split.name_split();
  name_split = HoldoutSplitCalculator::Run(image_names, selection);
  if (name_split->failure().has_value()) {
    return split;
  }
  std::map<std::string, std::size_t> index_by_name;
  for (std::size_t index = 0; index < image_names.size(); ++index) {
    index_by_name.emplace(image_names[index], index);
  }
  for (const std::string& name : name_split->optimization_names()) {
    optimization_indices.push_back(index_by_name.at(name));
  }
  std::vector<std::size_t>& holdout_indices = split.holdout_indices();
  for (const std::string& name : name_split->holdout_names()) {
    holdout_indices.push_back(index_by_name.at(name));
  }
  return split;
}

}  // namespace phase::core::geometry

#include "core/geometry/subset_selection/holdout_split_calculator.h"

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

namespace phase::core::geometry {

HoldoutRuleKind HoldoutSelection::kind() const {
  return kind_;
}

void HoldoutSelection::set_kind(HoldoutRuleKind kind) {
  kind_ = kind;
}

int HoldoutSelection::every_nth() const {
  return every_nth_;
}

void HoldoutSelection::set_every_nth(int every_nth) {
  every_nth_ = every_nth;
}

const std::vector<std::string>& HoldoutSelection::holdout_names() const {
  return holdout_names_;
}

std::vector<std::string>& HoldoutSelection::holdout_names() {
  return holdout_names_;
}

void HoldoutSelection::set_holdout_names(const std::vector<std::string>& holdout_names) {
  holdout_names_ = holdout_names;
}

const std::vector<std::string>& HoldoutSplit::optimization_names() const {
  return optimization_names_;
}

std::vector<std::string>& HoldoutSplit::optimization_names() {
  return optimization_names_;
}

void HoldoutSplit::set_optimization_names(const std::vector<std::string>& optimization_names) {
  optimization_names_ = optimization_names;
}

const std::vector<std::string>& HoldoutSplit::holdout_names() const {
  return holdout_names_;
}

std::vector<std::string>& HoldoutSplit::holdout_names() {
  return holdout_names_;
}

void HoldoutSplit::set_holdout_names(const std::vector<std::string>& holdout_names) {
  holdout_names_ = holdout_names;
}

const std::optional<HoldoutSplitFailure>& HoldoutSplit::failure() const {
  return failure_;
}

void HoldoutSplit::set_failure(const std::optional<HoldoutSplitFailure>& failure) {
  failure_ = failure;
}

const std::string& HoldoutSplit::failure_image_name() const {
  return failure_image_name_;
}

void HoldoutSplit::set_failure_image_name(const std::string& failure_image_name) {
  failure_image_name_ = failure_image_name;
}

std::size_t HoldoutSplit::missing_name_count() const {
  return missing_name_count_;
}

void HoldoutSplit::set_missing_name_count(std::size_t missing_name_count) {
  missing_name_count_ = missing_name_count;
}

HoldoutSplit HoldoutSplitCalculator::Run(const std::vector<std::string>& image_names,
                                         const HoldoutSelection& selection) {
  std::vector<std::string> sorted_names = image_names;
  std::sort(sorted_names.begin(), sorted_names.end());
  const std::vector<std::string>::const_iterator duplicate =
      std::adjacent_find(sorted_names.begin(), sorted_names.end());
  if (duplicate != sorted_names.end()) {
    HoldoutSplit rejected = Reject(HoldoutSplitFailure::kDuplicatedImageName);
    rejected.set_failure_image_name(*duplicate);
    return rejected;
  }

  HoldoutSplit split = selection.kind() == HoldoutRuleKind::kEveryNth
                           ? SplitEveryNth(sorted_names, selection.every_nth())
                           : SplitByList(sorted_names, selection.holdout_names());
  if (split.failure().has_value()) {
    return split;
  }
  if (split.holdout_names().empty()) {
    return Reject(HoldoutSplitFailure::kNoHoldoutImage);
  }
  if (split.optimization_names().empty()) {
    return Reject(HoldoutSplitFailure::kNoOptimizationImage);
  }
  return split;
}

HoldoutSplit HoldoutSplitCalculator::Reject(HoldoutSplitFailure failure) {
  HoldoutSplit rejected;
  rejected.set_failure(failure);
  return rejected;
}

HoldoutSplit HoldoutSplitCalculator::SplitEveryNth(const std::vector<std::string>& sorted_names,
                                                   int every_nth) {
  if (every_nth < 2) {
    return Reject(HoldoutSplitFailure::kIntervalTooSmall);
  }
  HoldoutSplit split;
  std::vector<std::string>& split_holdout_names = split.holdout_names();
  std::vector<std::string>& split_optimization_names = split.optimization_names();
  const std::size_t interval = static_cast<std::size_t>(every_nth);
  for (std::size_t index = 0; index < sorted_names.size(); ++index) {
    if (index % interval == 0) {
      split_holdout_names.push_back(sorted_names[index]);
    } else {
      split_optimization_names.push_back(sorted_names[index]);
    }
  }
  return split;
}

HoldoutSplit HoldoutSplitCalculator::SplitByList(const std::vector<std::string>& sorted_names,
                                                 const std::vector<std::string>& holdout_names) {
  if (holdout_names.empty()) {
    return Reject(HoldoutSplitFailure::kEmptyHoldoutList);
  }
  const std::set<std::string> listed(holdout_names.begin(), holdout_names.end());
  std::size_t missing_count = 0;
  const std::string* first_missing = nullptr;
  for (const auto& name : holdout_names) {
    if (!std::binary_search(sorted_names.begin(), sorted_names.end(), name)) {
      ++missing_count;
      if (first_missing == nullptr) {
        first_missing = &name;
      }
    }
  }
  if (first_missing != nullptr) {
    HoldoutSplit rejected = Reject(HoldoutSplitFailure::kUnknownListedName);
    rejected.set_failure_image_name(*first_missing);
    rejected.set_missing_name_count(missing_count);
    return rejected;
  }
  HoldoutSplit split;
  std::vector<std::string>& split_holdout_names = split.holdout_names();
  std::vector<std::string>& split_optimization_names = split.optimization_names();
  for (const auto& name : sorted_names) {
    if (listed.count(name) > 0) {
      split_holdout_names.push_back(name);
    } else {
      split_optimization_names.push_back(name);
    }
  }
  return split;
}

}  // namespace phase::core::geometry

#ifndef CORE_GEOMETRY_SUBSET_SELECTION_HOLDOUT_SPLIT_CALCULATOR_H_
#define CORE_GEOMETRY_SUBSET_SELECTION_HOLDOUT_SPLIT_CALCULATOR_H_

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace phase::core::geometry {

enum class HoldoutRuleKind {
  kEveryNth,
  kList,
};

class HoldoutSelection {
 public:
  HoldoutRuleKind kind() const;
  void set_kind(HoldoutRuleKind kind);
  int every_nth() const;
  void set_every_nth(int every_nth);
  const std::vector<std::string>& holdout_names() const;
  std::vector<std::string>& holdout_names();
  void set_holdout_names(const std::vector<std::string>& holdout_names);

 private:
  HoldoutRuleKind kind_ = HoldoutRuleKind::kEveryNth;
  int every_nth_ = 8;
  std::vector<std::string> holdout_names_;
};

enum class HoldoutSplitFailure {
  kDuplicatedImageName,
  kIntervalTooSmall,
  kEmptyHoldoutList,
  kUnknownListedName,
  kNoHoldoutImage,
  kNoOptimizationImage,
};

class HoldoutSplit {
 public:
  const std::vector<std::string>& optimization_names() const;
  std::vector<std::string>& optimization_names();
  void set_optimization_names(const std::vector<std::string>& optimization_names);
  const std::vector<std::string>& holdout_names() const;
  std::vector<std::string>& holdout_names();
  void set_holdout_names(const std::vector<std::string>& holdout_names);
  const std::optional<HoldoutSplitFailure>& failure() const;
  void set_failure(const std::optional<HoldoutSplitFailure>& failure);
  const std::string& failure_image_name() const;
  void set_failure_image_name(const std::string& failure_image_name);
  std::size_t missing_name_count() const;
  void set_missing_name_count(std::size_t missing_name_count);

 private:
  std::vector<std::string> optimization_names_;
  std::vector<std::string> holdout_names_;
  std::optional<HoldoutSplitFailure> failure_;
  std::string failure_image_name_;
  std::size_t missing_name_count_ = 0;
};

class HoldoutSplitCalculator {
 public:
  static HoldoutSplit Run(const std::vector<std::string>& image_names,
                          const HoldoutSelection& selection);

 private:
  static HoldoutSplit Reject(HoldoutSplitFailure failure);
  static HoldoutSplit SplitEveryNth(const std::vector<std::string>& sorted_names, int every_nth);
  static HoldoutSplit SplitByList(const std::vector<std::string>& sorted_names,
                                  const std::vector<std::string>& holdout_names);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SUBSET_SELECTION_HOLDOUT_SPLIT_CALCULATOR_H_

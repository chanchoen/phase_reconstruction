#ifndef CORE_GEOMETRY_SUBSET_SELECTION_VIEW_VISIT_SCHEDULER_H_
#define CORE_GEOMETRY_SUBSET_SELECTION_VIEW_VISIT_SCHEDULER_H_

#include <cstdint>
#include <random>
#include <vector>

namespace phase::core::geometry {

class ViewVisit {
 public:
  int view_index() const;
  void set_view_index(int view_index);
  int next_view_index() const;
  void set_next_view_index(int next_view_index);

 private:
  int view_index_ = 0;
  int next_view_index_ = 0;
};

class ViewVisitScheduler {
 public:
  ViewVisitScheduler(int view_count, std::uint32_t random_seed);

  ViewVisit Run(int iteration);

 private:
  void AdvanceViewOrder(int iteration);
  int ViewIndex(int iteration) const;
  int NextViewIndex(int iteration) const;

  static constexpr std::uint32_t kViewOrderStream_ = 0x76696577u;

  int view_count_;
  std::mt19937 view_order_engine_;
  std::vector<int> view_order_;
  std::vector<int> next_view_order_;
  int view_order_epoch_ = 0;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SUBSET_SELECTION_VIEW_VISIT_SCHEDULER_H_

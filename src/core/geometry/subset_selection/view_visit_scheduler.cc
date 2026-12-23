#include "core/geometry/subset_selection/view_visit_scheduler.h"

#include <cstddef>
#include <utility>

#include "core/geometry/subset_selection/view_visit_order_calculator_with_shuffle.h"

namespace phase::core::geometry {

int ViewVisit::view_index() const {
  return view_index_;
}

void ViewVisit::set_view_index(int view_index) {
  view_index_ = view_index;
}

int ViewVisit::next_view_index() const {
  return next_view_index_;
}

void ViewVisit::set_next_view_index(int next_view_index) {
  next_view_index_ = next_view_index;
}

ViewVisitScheduler::ViewVisitScheduler(int view_count, std::uint32_t random_seed)
    : view_count_(view_count) {
  std::seed_seq view_order_seed{random_seed, kViewOrderStream_};
  view_order_engine_.seed(view_order_seed);
  view_order_ = ViewVisitOrderCalculatorWithShuffle::Run(view_count_, &view_order_engine_);
  next_view_order_ = ViewVisitOrderCalculatorWithShuffle::Run(view_count_, &view_order_engine_);
}

ViewVisit ViewVisitScheduler::Run(int iteration) {
  AdvanceViewOrder(iteration);
  ViewVisit visit;
  visit.set_view_index(ViewIndex(iteration));
  visit.set_next_view_index(NextViewIndex(iteration));
  return visit;
}

void ViewVisitScheduler::AdvanceViewOrder(int iteration) {
  const int epoch = iteration / view_count_;
  while (view_order_epoch_ < epoch) {
    view_order_ = std::move(next_view_order_);
    next_view_order_ = ViewVisitOrderCalculatorWithShuffle::Run(view_count_, &view_order_engine_);
    ++view_order_epoch_;
  }
}

int ViewVisitScheduler::ViewIndex(int iteration) const {
  return view_order_[static_cast<std::size_t>(iteration % view_count_)];
}

int ViewVisitScheduler::NextViewIndex(int iteration) const {
  const std::size_t position = static_cast<std::size_t>(iteration % view_count_);
  return position + 1 < view_order_.size() ? view_order_[position + 1] : next_view_order_.front();
}

}  // namespace phase::core::geometry

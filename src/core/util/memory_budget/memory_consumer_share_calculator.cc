#include "core/util/memory_budget/memory_consumer_share_calculator.h"

#include <algorithm>
#include <numeric>

namespace phase::core::util {

const std::string& MemoryConsumerDemand::name() const {
  return name_;
}

void MemoryConsumerDemand::set_name(const std::string& name) {
  name_ = name;
}

std::size_t MemoryConsumerDemand::minimum_bytes() const {
  return minimum_bytes_;
}

void MemoryConsumerDemand::set_minimum_bytes(std::size_t minimum_bytes) {
  minimum_bytes_ = minimum_bytes;
}

std::size_t MemoryConsumerDemand::wanted_bytes() const {
  return wanted_bytes_;
}

void MemoryConsumerDemand::set_wanted_bytes(std::size_t wanted_bytes) {
  wanted_bytes_ = wanted_bytes;
}

int MemoryConsumerDemand::priority() const {
  return priority_;
}

void MemoryConsumerDemand::set_priority(int priority) {
  priority_ = priority;
}

const std::string& MemoryConsumerShare::name() const {
  return name_;
}

void MemoryConsumerShare::set_name(const std::string& name) {
  name_ = name;
}

std::size_t MemoryConsumerShare::allowed_bytes() const {
  return allowed_bytes_;
}

void MemoryConsumerShare::set_allowed_bytes(std::size_t allowed_bytes) {
  allowed_bytes_ = allowed_bytes;
}

std::vector<MemoryConsumerShare> MemoryConsumerShareCalculator::Run(
    std::size_t budget_bytes, const std::vector<MemoryConsumerDemand>& demands) {
  std::vector<MemoryConsumerShare> shares(demands.size());
  for (std::size_t index = 0; index < demands.size(); ++index) {
    shares[index].set_name(demands[index].name());
  }
  const std::vector<std::size_t> order = CalculatePriorityOrder(demands);
  std::size_t remaining = GrantMinimums(demands, order, budget_bytes, &shares);
  std::size_t group_begin = 0;
  while (group_begin < order.size() && remaining > 0) {
    const std::size_t group_end = CalculateGroupEnd(demands, order, group_begin);
    remaining = GrantGroup(demands, order, group_begin, group_end, remaining, &shares);
    group_begin = group_end;
  }
  return shares;
}

std::vector<std::size_t> MemoryConsumerShareCalculator::CalculatePriorityOrder(
    const std::vector<MemoryConsumerDemand>& demands) {
  std::vector<std::size_t> order(demands.size());
  std::iota(order.begin(), order.end(), 0);
  std::stable_sort(order.begin(), order.end(), [&demands](std::size_t a, std::size_t b) {
    return demands[a].priority() > demands[b].priority();
  });
  return order;
}

std::size_t MemoryConsumerShareCalculator::GrantMinimums(
    const std::vector<MemoryConsumerDemand>& demands, const std::vector<std::size_t>& order,
    std::size_t remaining, std::vector<MemoryConsumerShare>* shares) {
  for (std::size_t index : order) {
    const std::size_t minimum =
        std::min(demands[index].minimum_bytes(), demands[index].wanted_bytes());
    const std::size_t granted = std::min(minimum, remaining);
    (*shares)[index].set_allowed_bytes(granted);
    remaining -= granted;
  }
  return remaining;
}

std::size_t MemoryConsumerShareCalculator::CalculateGroupEnd(
    const std::vector<MemoryConsumerDemand>& demands, const std::vector<std::size_t>& order,
    std::size_t group_begin) {
  std::size_t group_end = group_begin;
  while (group_end < order.size() &&
         demands[order[group_end]].priority() == demands[order[group_begin]].priority()) {
    ++group_end;
  }
  return group_end;
}

std::size_t MemoryConsumerShareCalculator::GrantGroup(
    const std::vector<MemoryConsumerDemand>& demands, const std::vector<std::size_t>& order,
    std::size_t group_begin, std::size_t group_end, std::size_t remaining,
    std::vector<MemoryConsumerShare>* shares) {
  std::size_t group_need = 0;
  for (std::size_t position = group_begin; position < group_end; ++position) {
    const std::size_t index = order[position];
    group_need += demands[index].wanted_bytes() - (*shares)[index].allowed_bytes();
  }
  if (group_need > remaining) {
    SplitAcrossGroup(demands, order, group_begin, group_end, group_need, remaining, shares);
    return 0;
  }
  for (std::size_t position = group_begin; position < group_end; ++position) {
    const std::size_t index = order[position];
    (*shares)[index].set_allowed_bytes(demands[index].wanted_bytes());
  }
  return remaining - group_need;
}

void MemoryConsumerShareCalculator::SplitAcrossGroup(
    const std::vector<MemoryConsumerDemand>& demands, const std::vector<std::size_t>& order,
    std::size_t group_begin, std::size_t group_end, std::size_t group_need, std::size_t pool,
    std::vector<MemoryConsumerShare>* shares) {
  std::size_t remaining = pool;
  std::vector<std::size_t> needs;
  for (std::size_t position = group_begin; position < group_end; ++position) {
    const std::size_t index = order[position];
    MemoryConsumerShare& share = (*shares)[index];
    const std::size_t need = demands[index].wanted_bytes() - share.allowed_bytes();
    const std::size_t granted =
        static_cast<std::size_t>(static_cast<long double>(pool) * static_cast<long double>(need) /
                                 static_cast<long double>(group_need));
    share.set_allowed_bytes(share.allowed_bytes() + granted);
    remaining -= granted;
    needs.push_back(need - granted);
  }
  for (std::size_t position = group_begin; position < group_end && remaining > 0; ++position) {
    const std::size_t extra = std::min(remaining, needs[position - group_begin]);
    MemoryConsumerShare& share = (*shares)[order[position]];
    share.set_allowed_bytes(share.allowed_bytes() + extra);
    remaining -= extra;
  }
}

}  // namespace phase::core::util

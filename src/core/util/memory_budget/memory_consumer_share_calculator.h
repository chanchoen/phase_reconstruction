#ifndef CORE_UTIL_MEMORY_BUDGET_MEMORY_CONSUMER_SHARE_CALCULATOR_H_
#define CORE_UTIL_MEMORY_BUDGET_MEMORY_CONSUMER_SHARE_CALCULATOR_H_

#include <cstddef>
#include <string>
#include <vector>

namespace phase::core::util {

class MemoryConsumerShare {
 public:
  const std::string& name() const;
  void set_name(const std::string& name);
  std::size_t allowed_bytes() const;
  void set_allowed_bytes(std::size_t allowed_bytes);

 private:
  std::string name_;
  std::size_t allowed_bytes_ = 0;
};

class MemoryConsumerDemand {
 public:
  const std::string& name() const;
  void set_name(const std::string& name);
  std::size_t minimum_bytes() const;
  void set_minimum_bytes(std::size_t minimum_bytes);
  std::size_t wanted_bytes() const;
  void set_wanted_bytes(std::size_t wanted_bytes);
  int priority() const;
  void set_priority(int priority);

 private:
  std::string name_;
  std::size_t minimum_bytes_ = 0;
  std::size_t wanted_bytes_ = 0;
  int priority_ = 0;
};

class MemoryConsumerShareCalculator {
 public:
  static std::vector<MemoryConsumerShare> Run(std::size_t budget_bytes,
                                              const std::vector<MemoryConsumerDemand>& demands);

 private:
  static std::vector<std::size_t> CalculatePriorityOrder(
      const std::vector<MemoryConsumerDemand>& demands);
  static std::size_t GrantMinimums(const std::vector<MemoryConsumerDemand>& demands,
                                   const std::vector<std::size_t>& order, std::size_t remaining,
                                   std::vector<MemoryConsumerShare>* shares);
  static std::size_t CalculateGroupEnd(const std::vector<MemoryConsumerDemand>& demands,
                                       const std::vector<std::size_t>& order,
                                       std::size_t group_begin);
  static std::size_t GrantGroup(const std::vector<MemoryConsumerDemand>& demands,
                                const std::vector<std::size_t>& order, std::size_t group_begin,
                                std::size_t group_end, std::size_t remaining,
                                std::vector<MemoryConsumerShare>* shares);
  static void SplitAcrossGroup(const std::vector<MemoryConsumerDemand>& demands,
                               const std::vector<std::size_t>& order, std::size_t group_begin,
                               std::size_t group_end, std::size_t group_need, std::size_t pool,
                               std::vector<MemoryConsumerShare>* shares);
};

}  // namespace phase::core::util

#endif  // CORE_UTIL_MEMORY_BUDGET_MEMORY_CONSUMER_SHARE_CALCULATOR_H_

#ifndef CORE_UTIL_MEMORY_BUDGET_MEBIBYTE_TEXT_CALCULATOR_H_
#define CORE_UTIL_MEMORY_BUDGET_MEBIBYTE_TEXT_CALCULATOR_H_

#include <cstddef>
#include <string>

namespace phase::core::util {

class MebibyteTextCalculator {
 public:
  static std::string Run(std::size_t bytes);

 private:
  static constexpr double kMebibyte_ = 1024.0 * 1024.0;
};

}  // namespace phase::core::util

#endif  // CORE_UTIL_MEMORY_BUDGET_MEBIBYTE_TEXT_CALCULATOR_H_

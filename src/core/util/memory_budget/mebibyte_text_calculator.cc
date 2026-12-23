#include "core/util/memory_budget/mebibyte_text_calculator.h"

namespace phase::core::util {

std::string MebibyteTextCalculator::Run(std::size_t bytes) {
  return std::to_string(static_cast<long long>(static_cast<double>(bytes) / kMebibyte_));
}

}  // namespace phase::core::util

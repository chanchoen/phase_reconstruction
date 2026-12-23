#ifndef APPS_LIBRARY_SFM_MATCHER_CHOICE_CALCULATOR_H_
#define APPS_LIBRARY_SFM_MATCHER_CHOICE_CALCULATOR_H_

#include <cstddef>

#include "domain/sfm/sfm_matcher.h"
#include "phase/image_sequence.h"

namespace phase::apps::library {

class SfmMatcherChoiceCalculator {
 public:
  static domain::sfm::SfmMatcherChoice Run(ImageOrder image_order, std::size_t image_count);

  static constexpr std::size_t kMaxAllPairsImageCount_ = 200;
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_SFM_MATCHER_CHOICE_CALCULATOR_H_

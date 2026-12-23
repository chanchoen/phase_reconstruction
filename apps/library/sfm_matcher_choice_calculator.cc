#include "apps/library/sfm_matcher_choice_calculator.h"

namespace phase::apps::library {

domain::sfm::SfmMatcherChoice SfmMatcherChoiceCalculator::Run(ImageOrder image_order,
                                                              std::size_t image_count) {
  switch (image_order) {
    case ImageOrder::kAnyOrder:
      return image_count <= kMaxAllPairsImageCount_ ? domain::sfm::SfmMatcherChoice::kExhaustive
                                                    : domain::sfm::SfmMatcherChoice::kVocabTree;
    case ImageOrder::kInSequence:
      break;
  }
  return domain::sfm::SfmMatcherChoice::kSequential;
}

}  // namespace phase::apps::library

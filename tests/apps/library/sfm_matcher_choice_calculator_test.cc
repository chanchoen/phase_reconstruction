#include "apps/library/sfm_matcher_choice_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>

namespace phase::apps::library {

using domain::sfm::SfmMatcherChoice;

TEST(SfmMatcherChoiceCalculatorTest, MatchesNeighboursWhenTheImagesAreInSequence) {
  for (const std::size_t image_count : {std::size_t{0}, std::size_t{2}, std::size_t{5000}}) {
    EXPECT_EQ(SfmMatcherChoiceCalculator::Run(ImageOrder::kInSequence, image_count),
              SfmMatcherChoice::kSequential);
  }
}

TEST(SfmMatcherChoiceCalculatorTest, MatchesEveryPairOfAFewImagesInAnyOrder) {
  EXPECT_EQ(SfmMatcherChoiceCalculator::Run(ImageOrder::kAnyOrder, 2),
            SfmMatcherChoice::kExhaustive);
  EXPECT_EQ(SfmMatcherChoiceCalculator::Run(ImageOrder::kAnyOrder,
                                            SfmMatcherChoiceCalculator::kMaxAllPairsImageCount_),
            SfmMatcherChoice::kExhaustive);
}

TEST(SfmMatcherChoiceCalculatorTest, MatchesSimilarImagesOfManyImagesInAnyOrder) {
  EXPECT_EQ(SfmMatcherChoiceCalculator::Run(
                ImageOrder::kAnyOrder, SfmMatcherChoiceCalculator::kMaxAllPairsImageCount_ + 1),
            SfmMatcherChoice::kVocabTree);
}

}  // namespace phase::apps::library

#ifndef DOMAIN_SFM_SFM_MATCHER_H_
#define DOMAIN_SFM_SFM_MATCHER_H_

namespace phase::domain::sfm {

enum class SfmMatcher { kSequential, kExhaustive, kVocabTree };

enum class SfmMatcherChoice { kAuto, kSequential, kExhaustive, kVocabTree };

}  // namespace phase::domain::sfm

#endif  // DOMAIN_SFM_SFM_MATCHER_H_

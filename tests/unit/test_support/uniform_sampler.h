#ifndef TEST_UNIT_TEST_SUPPORT_UNIFORM_SAMPLER_H_
#define TEST_UNIT_TEST_SUPPORT_UNIFORM_SAMPLER_H_

#include <cstdint>
#include <random>

namespace phase::test_support {

class UniformSampler {
 public:
  explicit UniformSampler(std::uint32_t seed) : engine_(seed) {}

  float Sample(float low, float high) {
    const float unit = static_cast<float>(engine_() >> 8) * (1.0f / 16777216.0f);
    return low + (high - low) * unit;
  }

 private:
  std::mt19937 engine_;
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_UNIFORM_SAMPLER_H_

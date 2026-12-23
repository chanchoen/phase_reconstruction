#include "core/geometry/splatting/clamped_ray_slope_calculator.h"

#include <gtest/gtest.h>

#include "core/geometry/splatting/ewa_projection_calculator.h"

namespace phase::core::geometry {

struct ClampedRaySlopeCalculatorTest {
  static constexpr float kFocalLength_ = 500.0f;
  static constexpr int kWidth_ = 640;
  static constexpr float kMargin_ = 1.3f;
};

TEST(ClampedRaySlopeCalculator, SlopeInsideLimitsIsUnchanged) {
  for (const auto& slope : {-0.8f, -0.1f, 0.0f, 0.37f, 0.8f}) {
    const ClampedRaySlope clamped = ClampedRaySlopeCalculator::Run(
        slope, 0.5f * ClampedRaySlopeCalculatorTest::kWidth_,
        ClampedRaySlopeCalculatorTest::kFocalLength_, ClampedRaySlopeCalculatorTest::kWidth_,
        ClampedRaySlopeCalculatorTest::kMargin_);
    EXPECT_EQ(clamped.slope(), slope);
    EXPECT_FALSE(clamped.is_clamped());
  }
}

TEST(ClampedRaySlopeCalculator, CenteredPrincipalPointClampsToMarginTimesHalfFov) {
  const float tan_half_fov =
      0.5f * ClampedRaySlopeCalculatorTest::kWidth_ / ClampedRaySlopeCalculatorTest::kFocalLength_;
  const ClampedRaySlope positive = ClampedRaySlopeCalculator::Run(
      5.0f, 0.5f * ClampedRaySlopeCalculatorTest::kWidth_,
      ClampedRaySlopeCalculatorTest::kFocalLength_, ClampedRaySlopeCalculatorTest::kWidth_,
      ClampedRaySlopeCalculatorTest::kMargin_);
  EXPECT_NEAR(positive.slope(), ClampedRaySlopeCalculatorTest::kMargin_ * tan_half_fov, 1e-6f);
  EXPECT_TRUE(positive.is_clamped());
  const ClampedRaySlope negative = ClampedRaySlopeCalculator::Run(
      -5.0f, 0.5f * ClampedRaySlopeCalculatorTest::kWidth_,
      ClampedRaySlopeCalculatorTest::kFocalLength_, ClampedRaySlopeCalculatorTest::kWidth_,
      ClampedRaySlopeCalculatorTest::kMargin_);
  EXPECT_NEAR(negative.slope(), -ClampedRaySlopeCalculatorTest::kMargin_ * tan_half_fov, 1e-6f);
  EXPECT_TRUE(negative.is_clamped());
}

TEST(ClampedRaySlopeCalculator, OffCenterPrincipalPointUsesPerSideLimits) {
  const float principal_point = 100.0f;
  const float slack = (ClampedRaySlopeCalculatorTest::kMargin_ - 1.0f) * 0.5f *
                      ClampedRaySlopeCalculatorTest::kWidth_ /
                      ClampedRaySlopeCalculatorTest::kFocalLength_;
  EXPECT_NEAR(ClampedRaySlopeCalculator::Run(
                  -4.0f, principal_point, ClampedRaySlopeCalculatorTest::kFocalLength_,
                  ClampedRaySlopeCalculatorTest::kWidth_, ClampedRaySlopeCalculatorTest::kMargin_)
                  .slope(),
              -(principal_point / ClampedRaySlopeCalculatorTest::kFocalLength_ + slack), 1e-6f);
  EXPECT_NEAR(ClampedRaySlopeCalculator::Run(
                  4.0f, principal_point, ClampedRaySlopeCalculatorTest::kFocalLength_,
                  ClampedRaySlopeCalculatorTest::kWidth_, ClampedRaySlopeCalculatorTest::kMargin_)
                  .slope(),
              (ClampedRaySlopeCalculatorTest::kWidth_ - principal_point) /
                      ClampedRaySlopeCalculatorTest::kFocalLength_ +
                  slack,
              1e-6f);
}

TEST(ClampedRaySlopeCalculator, UnitMarginClampsAtImageBorder) {
  const ClampedRaySlope clamped = ClampedRaySlopeCalculator::Run(
      3.0f, 0.5f * ClampedRaySlopeCalculatorTest::kWidth_,
      ClampedRaySlopeCalculatorTest::kFocalLength_, ClampedRaySlopeCalculatorTest::kWidth_, 1.0f);
  EXPECT_NEAR(
      clamped.slope(),
      0.5f * ClampedRaySlopeCalculatorTest::kWidth_ / ClampedRaySlopeCalculatorTest::kFocalLength_,
      1e-6f);
  EXPECT_TRUE(clamped.is_clamped());
}

TEST(ClampedRaySlopeCalculator, SlopeOnLimitIsNotClamped) {
  const float limit =
      ClampedRaySlopeCalculator::Run(1e6f, 0.5f * ClampedRaySlopeCalculatorTest::kWidth_,
                                     ClampedRaySlopeCalculatorTest::kFocalLength_,
                                     ClampedRaySlopeCalculatorTest::kWidth_,
                                     ClampedRaySlopeCalculatorTest::kMargin_)
          .slope();
  const ClampedRaySlope on_limit = ClampedRaySlopeCalculator::Run(
      limit, 0.5f * ClampedRaySlopeCalculatorTest::kWidth_,
      ClampedRaySlopeCalculatorTest::kFocalLength_, ClampedRaySlopeCalculatorTest::kWidth_,
      ClampedRaySlopeCalculatorTest::kMargin_);
  EXPECT_EQ(on_limit.slope(), limit);
  EXPECT_FALSE(on_limit.is_clamped());
}

TEST(ClampedRaySlopeCalculator, DefaultEwaMarginIsTheContractValue) {
  EXPECT_EQ(EwaProjectionOptions{}.frustum_margin(), ClampedRaySlopeCalculatorTest::kMargin_);
}

}  // namespace phase::core::geometry

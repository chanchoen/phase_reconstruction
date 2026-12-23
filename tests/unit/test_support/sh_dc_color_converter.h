#ifndef TEST_UNIT_TEST_SUPPORT_SH_DC_COLOR_CONVERTER_H_
#define TEST_UNIT_TEST_SUPPORT_SH_DC_COLOR_CONVERTER_H_

namespace phase::test_support {

class ShDcColorConverter {
 public:
  static float ToCoefficient(float color) {
    return static_cast<float>((static_cast<double>(color) - 0.5) / kShDc_);
  }

  static float ToColor(float coefficient) {
    return static_cast<float>(kShDc_ * static_cast<double>(coefficient) + 0.5);
  }

 private:
  static constexpr double kShDc_ = 0.28209479177387814;
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_SH_DC_COLOR_CONVERTER_H_

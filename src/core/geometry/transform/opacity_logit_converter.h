#ifndef CORE_GEOMETRY_TRANSFORM_OPACITY_LOGIT_CONVERTER_H_
#define CORE_GEOMETRY_TRANSFORM_OPACITY_LOGIT_CONVERTER_H_

namespace phase::core::geometry {

class OpacityLogitConverter {
 public:
  static float ToOpacity(float logit);
  static double ToOpacity(double logit);
  static float ToLogit(float opacity);
  static double ToLogit(double opacity);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_TRANSFORM_OPACITY_LOGIT_CONVERTER_H_

#ifndef CORE_GEOMETRY_SPLATTING_CLAMPED_RAY_SLOPE_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_CLAMPED_RAY_SLOPE_CALCULATOR_H_

namespace phase::core::geometry {

class ClampedRaySlope {
 public:
  float slope() const;
  void set_slope(float slope);
  bool is_clamped() const;
  void set_is_clamped(bool is_clamped);

 private:
  float slope_ = 0.0f;
  bool is_clamped_ = false;
};

class ClampedRaySlopeCalculator {
 public:
  static ClampedRaySlope Run(float slope, float principal_point, float focal_length,
                             int image_extent, float frustum_margin);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_CLAMPED_RAY_SLOPE_CALCULATOR_H_

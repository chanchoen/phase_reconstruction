#ifndef DOMAIN_FRAME_FRAME_RECORD_H_
#define DOMAIN_FRAME_FRAME_RECORD_H_

namespace phase::domain::frame {

class FrameRecord {
 public:
  bool IsValid() const;

  int index() const;
  void set_index(int index);
  double timestamp() const;
  void set_timestamp(double timestamp);
  float sharpness() const;
  void set_sharpness(float sharpness);
  float difference_to_keyframe() const;
  void set_difference_to_keyframe(float difference_to_keyframe);

 private:
  int index_ = 0;
  double timestamp_ = 0.0;
  float sharpness_ = 0.0f;
  float difference_to_keyframe_ = 1.0f;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_FRAME_RECORD_H_

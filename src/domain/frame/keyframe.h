#ifndef DOMAIN_FRAME_KEYFRAME_H_
#define DOMAIN_FRAME_KEYFRAME_H_

#include <memory>

#include "domain/frame/frame_record.h"
#include "domain/frame/view_image_source.h"

namespace phase::domain::frame {

class Keyframe {
 public:
  bool IsValid() const;

  const FrameRecord& record() const;
  FrameRecord& record();
  void set_record(const FrameRecord& record);
  const std::shared_ptr<const ViewImageSource>& image_source() const;
  void set_image_source(std::shared_ptr<const ViewImageSource> image_source);

 private:
  FrameRecord record_;
  std::shared_ptr<const ViewImageSource> image_source_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_KEYFRAME_H_

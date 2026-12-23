#ifndef CORE_GEOMETRY_IMAGE_UNDISTORTION_MAP_GENERATOR_H_
#define CORE_GEOMETRY_IMAGE_UNDISTORTION_MAP_GENERATOR_H_

#include <memory>
#include <vector>

#include "domain/frame/distorted_camera.h"
#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class UndistortionMap {
 public:
  int width() const;
  void set_width(int width);
  int height() const;
  void set_height(int height);
  const std::vector<float>& source_x() const;
  std::vector<float>& source_x();
  void set_source_x(const std::vector<float>& source_x);
  const std::vector<float>& source_y() const;
  std::vector<float>& source_y();
  void set_source_y(const std::vector<float>& source_y);

 private:
  int width_ = 0;
  int height_ = 0;
  std::vector<float> source_x_;
  std::vector<float> source_y_;
};

class UndistortionMapGenerator {
 public:
  static std::shared_ptr<const UndistortionMap> Run(const domain::frame::DistortedCamera& source,
                                                    const domain::frame::PinholeCamera& output);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_UNDISTORTION_MAP_GENERATOR_H_

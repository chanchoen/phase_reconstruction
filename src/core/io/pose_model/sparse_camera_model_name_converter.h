#ifndef CORE_IO_POSE_MODEL_SPARSE_CAMERA_MODEL_NAME_CONVERTER_H_
#define CORE_IO_POSE_MODEL_SPARSE_CAMERA_MODEL_NAME_CONVERTER_H_

#include <array>
#include <string>
#include <string_view>

namespace phase::core::io {

class SparseCameraModelNameConverter {
 public:
  static std::string Run(int model_id);

 private:
  static constexpr std::array<std::string_view, 12> kNames_ = {"SIMPLE_PINHOLE",
                                                               "PINHOLE",
                                                               "SIMPLE_RADIAL",
                                                               "RADIAL",
                                                               "OPENCV",
                                                               "OPENCV_FISHEYE",
                                                               "FULL_OPENCV",
                                                               "FOV",
                                                               "SIMPLE_RADIAL_FISHEYE",
                                                               "RADIAL_FISHEYE",
                                                               "THIN_PRISM_FISHEYE",
                                                               "RAD_TAN_THIN_PRISM_FISHEYE"};
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_SPARSE_CAMERA_MODEL_NAME_CONVERTER_H_

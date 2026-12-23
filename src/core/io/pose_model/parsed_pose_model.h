#ifndef CORE_IO_POSE_MODEL_PARSED_POSE_MODEL_H_
#define CORE_IO_POSE_MODEL_PARSED_POSE_MODEL_H_

#include <array>
#include <cstdint>
#include <vector>

#include "core/io/pose_model/pose_model_camera_table.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class ParsedPoseModel {
 public:
  class Point {
   public:
    std::uint64_t point_id() const;
    void set_point_id(std::uint64_t point_id);
    const std::array<double, 3>& position() const;
    std::array<double, 3>& position();
    void set_position(const std::array<double, 3>& position);
    const std::array<std::uint8_t, 3>& color() const;
    std::array<std::uint8_t, 3>& color();
    void set_color(const std::array<std::uint8_t, 3>& color);
    double error() const;
    void set_error(double error);
    std::uint64_t track_length() const;
    void set_track_length(std::uint64_t track_length);
    const std::vector<std::uint32_t>& track_image_ids() const;
    std::vector<std::uint32_t>& track_image_ids();
    void set_track_image_ids(const std::vector<std::uint32_t>& track_image_ids);

   private:
    std::uint64_t point_id_ = 0;
    std::array<double, 3> position_ = {0.0, 0.0, 0.0};
    std::array<std::uint8_t, 3> color_ = {0, 0, 0};
    double error_ = 0.0;
    std::uint64_t track_length_ = 0;
    std::vector<std::uint32_t> track_image_ids_;
  };

  const PoseModelCameraTable& camera_table() const;
  PoseModelCameraTable& camera_table();
  void set_camera_table(const PoseModelCameraTable& camera_table);
  const std::vector<domain::frame::SparseImage>& images() const;
  std::vector<domain::frame::SparseImage>& images();
  void set_images(const std::vector<domain::frame::SparseImage>& images);
  const std::vector<Point>& points() const;
  std::vector<Point>& points();
  void set_points(const std::vector<Point>& points);

 private:
  PoseModelCameraTable camera_table_;
  std::vector<domain::frame::SparseImage> images_;
  std::vector<Point> points_;
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_PARSED_POSE_MODEL_H_

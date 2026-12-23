#include "core/geometry/image/undistortion_map_generator.h"

#include <cstddef>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/image/lens_distortion_calculator.h"

namespace phase::core::geometry {

std::shared_ptr<const UndistortionMap> UndistortionMapGenerator::Run(
    const domain::frame::DistortedCamera& source, const domain::frame::PinholeCamera& output) {
  const domain::frame::PinholeCamera& pinhole = source.pinhole();
  if (!pinhole.IsValid() || !output.IsValid()) {
    return nullptr;
  }
  const int output_width = output.width();
  const int output_height = output.height();
  std::shared_ptr<UndistortionMap> map = std::make_shared<UndistortionMap>();
  map->set_width(output_width);
  map->set_height(output_height);
  const std::size_t count =
      static_cast<std::size_t>(output_width) * static_cast<std::size_t>(output_height);
  std::vector<float>& source_x = map->source_x();
  std::vector<float>& source_y = map->source_y();
  source_x.resize(count);
  source_y.resize(count);
  const double output_fx = static_cast<double>(output.fx());
  const double output_fy = static_cast<double>(output.fy());
  const double output_cx = static_cast<double>(output.cx());
  const double output_cy = static_cast<double>(output.cy());
  const double source_fx = static_cast<double>(pinhole.fx());
  const double source_fy = static_cast<double>(pinhole.fy());
  const double source_cx = static_cast<double>(pinhole.cx());
  const double source_cy = static_cast<double>(pinhole.cy());
  const domain::frame::LensDistortion& distortion = source.distortion();
  std::size_t index = 0;
  for (int row = 0; row < output_height; ++row) {
    const double y = (static_cast<double>(row) + 0.5 - output_cy) / output_fy;
    for (int column = 0; column < output_width; ++column) {
      const double x = (static_cast<double>(column) + 0.5 - output_cx) / output_fx;
      const Eigen::Vector2d distorted =
          geometry::LensDistortionCalculator::Run(distortion, Eigen::Vector2d(x, y));
      source_x[index] = static_cast<float>(source_fx * distorted.x() + source_cx - 0.5);
      source_y[index] = static_cast<float>(source_fy * distorted.y() + source_cy - 0.5);
      ++index;
    }
  }
  return map;
}

int UndistortionMap::width() const {
  return width_;
}

void UndistortionMap::set_width(int width) {
  width_ = width;
}

int UndistortionMap::height() const {
  return height_;
}

void UndistortionMap::set_height(int height) {
  height_ = height;
}

const std::vector<float>& UndistortionMap::source_x() const {
  return source_x_;
}

std::vector<float>& UndistortionMap::source_x() {
  return source_x_;
}

void UndistortionMap::set_source_x(const std::vector<float>& source_x) {
  source_x_ = source_x;
}

const std::vector<float>& UndistortionMap::source_y() const {
  return source_y_;
}

std::vector<float>& UndistortionMap::source_y() {
  return source_y_;
}

void UndistortionMap::set_source_y(const std::vector<float>& source_y) {
  source_y_ = source_y;
}

}  // namespace phase::core::geometry

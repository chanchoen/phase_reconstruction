#ifndef TEST_UNIT_TEST_SUPPORT_KEYFRAME_SELECTION_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_KEYFRAME_SELECTION_TEST_SUPPORT_H_

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
#include <system_error>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/rgb_image.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::geometry::test_support {

using ::phase::test_support::ScopedTempDirectory;

inline Eigen::MatrixXf MakeCheckerboard(int rows, int columns, int square, int column_offset = 0) {
  Eigen::MatrixXf image(rows, columns);
  for (int row = 0; row < rows; ++row) {
    for (int column = 0; column < columns; ++column) {
      image(row, column) =
          static_cast<float>(((column + column_offset) / square + row / square) % 2);
    }
  }
  return image;
}

inline Eigen::MatrixXf BoxBlur(const Eigen::MatrixXf& image, int radius, int passes) {
  Eigen::MatrixXf current = image;
  const float weight = 1.0f / static_cast<float>(2 * radius + 1);
  for (int pass = 0; pass < passes; ++pass) {
    Eigen::MatrixXf horizontal(current.rows(), current.cols());
    for (Eigen::Index row = 0; row < current.rows(); ++row) {
      for (Eigen::Index column = 0; column < current.cols(); ++column) {
        float sum = 0.0f;
        for (int step = -radius; step <= radius; ++step) {
          const Eigen::Index source =
              std::clamp<Eigen::Index>(column + step, 0, current.cols() - 1);
          sum += current(row, source);
        }
        horizontal(row, column) = sum * weight;
      }
    }
    for (Eigen::Index row = 0; row < current.rows(); ++row) {
      for (Eigen::Index column = 0; column < current.cols(); ++column) {
        float sum = 0.0f;
        for (int step = -radius; step <= radius; ++step) {
          const Eigen::Index source = std::clamp<Eigen::Index>(row + step, 0, current.rows() - 1);
          sum += horizontal(source, column);
        }
        current(row, column) = sum * weight;
      }
    }
  }
  return current;
}

inline domain::frame::RgbImage ToRgbImage(const Eigen::MatrixXf& gray) {
  domain::frame::RgbImage image;
  image.set_width(static_cast<int>(gray.cols()));
  image.set_height(static_cast<int>(gray.rows()));
  std::vector<std::uint8_t>& pixels = image.pixels();
  pixels.resize(static_cast<std::size_t>(gray.size()) * 3);
  for (Eigen::Index row = 0; row < gray.rows(); ++row) {
    for (Eigen::Index column = 0; column < gray.cols(); ++column) {
      const std::uint8_t value = static_cast<std::uint8_t>(
          std::lround(std::clamp(gray(row, column), 0.0f, 1.0f) * 255.0f));
      const std::size_t offset = static_cast<std::size_t>(row * gray.cols() + column) * 3;
      pixels[offset] = value;
      pixels[offset + 1] = value;
      pixels[offset + 2] = value;
    }
  }
  return image;
}

}  // namespace phase::core::geometry::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_KEYFRAME_SELECTION_TEST_SUPPORT_H_

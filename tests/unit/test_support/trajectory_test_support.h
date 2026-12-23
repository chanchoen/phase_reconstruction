#ifndef TEST_UNIT_TEST_SUPPORT_TRAJECTORY_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_TRAJECTORY_TEST_SUPPORT_H_

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <random>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/camera_trajectory.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::io::test_support {

inline Eigen::Matrix4d RecordedPose(const Eigen::Matrix4d& world_from_camera,
                                    domain::frame::TrajectoryAxes camera_axes,
                                    domain::frame::TrajectoryWorldUp world_up) {
  Eigen::Matrix4d recorded = world_from_camera;
  if (world_up == domain::frame::TrajectoryWorldUp::kYUp) {
    recorded.row(1) = world_from_camera.row(2);
    recorded.row(2) = -world_from_camera.row(1);
  }
  if (camera_axes == domain::frame::TrajectoryAxes::kOpenGl) {
    recorded.col(1) *= -1.0;
    recorded.col(2) *= -1.0;
  }
  return recorded;
}

using ScopedTrajectoryDirectory = ::phase::test_support::ScopedTempDirectory;

inline Eigen::Matrix4d MakePose(const Eigen::Vector3d& axis, double angle,
                                const Eigen::Vector3d& position) {
  Eigen::Matrix4d pose = Eigen::Matrix4d::Identity();
  pose.topLeftCorner<3, 3>() = Eigen::AngleAxisd(angle, axis.normalized()).toRotationMatrix();
  pose.topRightCorner<3, 1>() = position;
  return pose;
}

inline std::string MatrixJson(const Eigen::MatrixXd& matrix) {
  std::ostringstream stream;
  stream.imbue(std::locale::classic());
  stream << std::setprecision(17) << '[';
  for (Eigen::Index row = 0; row < matrix.rows(); ++row) {
    stream << (row == 0 ? "[" : ", [");
    for (Eigen::Index column = 0; column < matrix.cols(); ++column) {
      stream << (column == 0 ? "" : ", ") << matrix(row, column);
    }
    stream << ']';
  }
  stream << ']';
  return stream.str();
}

struct ArkitFrameFixture {
  std::string name;
  double timestamp = 0.0;
  Eigen::Matrix4d pose = Eigen::Matrix4d::Identity();
  bool has_aligned_pose = false;
  Eigen::Matrix4d aligned_pose = Eigen::Matrix4d::Identity();
  double fx = 100.0;
  double fy = 100.0;
  double cx = 32.0;
  double cy = 24.0;
};

inline std::string ArkitJson(const std::vector<ArkitFrameFixture>& frames) {
  std::ostringstream stream;
  stream.imbue(std::locale::classic());
  stream << std::setprecision(17) << "{\n";
  for (std::size_t index = 0; index < frames.size(); ++index) {
    const ArkitFrameFixture& frame = frames[index];
    Eigen::Matrix3d intrinsic;
    intrinsic << frame.fx, 0.0, frame.cx, 0.0, frame.fy, frame.cy, 0.0, 0.0, 1.0;
    stream << "  \"" << frame.name << "\": {\"timestamp\": " << frame.timestamp
           << ", \"pose\": " << MatrixJson(frame.pose)
           << ", \"intrinsic\": " << MatrixJson(intrinsic)
           << ", \"imu\": {\"gravity\": [0, -1, 0]}";
    if (frame.has_aligned_pose) {
      stream << ", \"aligned_pose\": " << MatrixJson(frame.aligned_pose);
    }
    stream << '}' << (index + 1 < frames.size() ? ",\n" : "\n");
  }
  stream << "}\n";
  return stream.str();
}

inline std::string TumLine(double timestamp, const Eigen::Matrix4d& pose) {
  const Eigen::Quaterniond rotation(Eigen::Matrix3d(pose.topLeftCorner<3, 3>()));
  std::ostringstream stream;
  stream.imbue(std::locale::classic());
  stream << std::setprecision(17) << timestamp << ' ' << pose(0, 3) << ' ' << pose(1, 3) << ' '
         << pose(2, 3) << ' ' << rotation.x() << ' ' << rotation.y() << ' ' << rotation.z() << ' '
         << rotation.w() << '\n';
  return stream.str();
}

inline std::vector<std::uint8_t> LiteralLz4Block(const std::vector<std::uint8_t>& bytes) {
  std::vector<std::uint8_t> block;
  std::size_t length = bytes.size();
  if (length < 15) {
    block.push_back(static_cast<std::uint8_t>(length << 4));
  } else {
    block.push_back(0xF0);
    length -= 15;
    while (length >= 255) {
      block.push_back(255);
      length -= 255;
    }
    block.push_back(static_cast<std::uint8_t>(length));
  }
  block.insert(block.end(), bytes.begin(), bytes.end());
  return block;
}

inline std::vector<std::uint8_t> DepthStreamBytes(const std::vector<Eigen::MatrixXf>& meters) {
  std::vector<std::uint8_t> stream;
  for (const auto& depth : meters) {
    std::vector<std::uint8_t> raw;
    for (Eigen::Index y = 0; y < depth.rows(); ++y) {
      for (Eigen::Index x = 0; x < depth.cols(); ++x) {
        const std::uint16_t millimeters =
            static_cast<std::uint16_t>(std::lround(depth(y, x) * 1000.0f));
        raw.push_back(static_cast<std::uint8_t>(millimeters & 0xFF));
        raw.push_back(static_cast<std::uint8_t>(millimeters >> 8));
      }
    }
    const std::vector<std::uint8_t> block = LiteralLz4Block(raw);
    const std::uint32_t size = static_cast<std::uint32_t>(block.size());
    stream.push_back(static_cast<std::uint8_t>(size & 0xFF));
    stream.push_back(static_cast<std::uint8_t>((size >> 8) & 0xFF));
    stream.push_back(static_cast<std::uint8_t>((size >> 16) & 0xFF));
    stream.push_back(static_cast<std::uint8_t>(size >> 24));
    stream.insert(stream.end(), block.begin(), block.end());
  }
  return stream;
}

inline void WriteDepthStream(const std::filesystem::path& path,
                             const std::vector<Eigen::MatrixXf>& meters) {
  const std::vector<std::uint8_t> stream = DepthStreamBytes(meters);
  std::ofstream(path, std::ios::binary)
      .write(reinterpret_cast<const char*>(stream.data()),
             static_cast<std::streamsize>(stream.size()));
}

}  // namespace phase::core::io::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_TRAJECTORY_TEST_SUPPORT_H_

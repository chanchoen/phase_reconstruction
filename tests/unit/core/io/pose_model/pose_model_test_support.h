#ifndef TEST_UNIT_CORE_IO_POSE_MODEL_POSE_MODEL_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_IO_POSE_MODEL_POSE_MODEL_TEST_SUPPORT_H_

#include <array>
#include <bit>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <locale>
#include <random>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "test_support/scoped_temp_directory.h"

namespace phase::core::io::test_support {

struct TestCamera {
  std::uint32_t camera_id = 0;
  std::int32_t model_id = 0;
  std::string model_name;
  std::uint64_t width = 0;
  std::uint64_t height = 0;
  std::vector<double> params;
};

struct TestObservation {
  double x = 0.0;
  double y = 0.0;
  std::int64_t point_id = -1;
};

struct TestImage {
  std::uint32_t image_id = 0;
  std::array<double, 4> quaternion = {1.0, 0.0, 0.0, 0.0};
  std::array<double, 3> translation = {0.0, 0.0, 0.0};
  std::uint32_t camera_id = 0;
  std::string name;
  std::vector<TestObservation> observations;
};

struct TestPoint {
  std::uint64_t point_id = 0;
  std::array<double, 3> position = {0.0, 0.0, 0.0};
  std::array<std::uint8_t, 3> color = {0, 0, 0};
  double error = 0.0;
  std::vector<std::pair<std::uint32_t, std::uint32_t>> track;
};

struct TestModel {
  std::vector<TestCamera> cameras;
  std::vector<TestImage> images;
  std::vector<TestPoint> points;
};

class ByteWriter {
 public:
  void Uint8(std::uint8_t value) { bytes_.push_back(static_cast<char>(value)); }
  void Uint32(std::uint32_t value) { Little(value, 4); }
  void Int32(std::int32_t value) { Little(std::bit_cast<std::uint32_t>(value), 4); }
  void Uint64(std::uint64_t value) { Little(value, 8); }
  void Int64(std::int64_t value) { Little(std::bit_cast<std::uint64_t>(value), 8); }
  void Double(double value) { Little(std::bit_cast<std::uint64_t>(value), 8); }
  void NullTerminated(const std::string& text) {
    bytes_ += text;
    bytes_.push_back('\0');
  }
  const std::string& bytes() const { return bytes_; }

 private:
  void Little(std::uint64_t value, int byte_count) {
    for (int index = 0; index < byte_count; ++index) {
      bytes_.push_back(static_cast<char>((value >> (8 * index)) & 0xffu));
    }
  }

  std::string bytes_;
};

inline std::string EncodeCamerasBinary(const std::vector<TestCamera>& cameras) {
  ByteWriter writer;
  writer.Uint64(cameras.size());
  for (const auto& camera : cameras) {
    writer.Uint32(camera.camera_id);
    writer.Int32(camera.model_id);
    writer.Uint64(camera.width);
    writer.Uint64(camera.height);
    for (const auto& param : camera.params) {
      writer.Double(param);
    }
  }
  return writer.bytes();
}

inline std::string EncodeImagesBinary(const std::vector<TestImage>& images) {
  ByteWriter writer;
  writer.Uint64(images.size());
  for (const auto& image : images) {
    writer.Uint32(image.image_id);
    for (const auto& value : image.quaternion) {
      writer.Double(value);
    }
    for (const auto& value : image.translation) {
      writer.Double(value);
    }
    writer.Uint32(image.camera_id);
    writer.NullTerminated(image.name);
    writer.Uint64(image.observations.size());
    for (const auto& observation : image.observations) {
      writer.Double(observation.x);
      writer.Double(observation.y);
      writer.Int64(observation.point_id);
    }
  }
  return writer.bytes();
}

inline std::string EncodePointsBinary(const std::vector<TestPoint>& points) {
  ByteWriter writer;
  writer.Uint64(points.size());
  for (const auto& point : points) {
    writer.Uint64(point.point_id);
    for (const auto& value : point.position) {
      writer.Double(value);
    }
    for (const auto& value : point.color) {
      writer.Uint8(value);
    }
    writer.Double(point.error);
    writer.Uint64(point.track.size());
    for (const auto& element : point.track) {
      writer.Int32(static_cast<std::int32_t>(element.first));
      writer.Int32(static_cast<std::int32_t>(element.second));
    }
  }
  return writer.bytes();
}

inline std::ostringstream MakeTextStream() {
  std::ostringstream stream;
  stream.imbue(std::locale::classic());
  stream << std::setprecision(17);
  return stream;
}

inline std::string EncodeCamerasText(const std::vector<TestCamera>& cameras) {
  std::ostringstream stream = MakeTextStream();
  stream << "# Camera list with one line of data per camera:\n"
         << "#   CAMERA_ID, MODEL, WIDTH, HEIGHT, PARAMS[]\n"
         << "# Number of cameras: " << cameras.size() << "\n";
  for (const auto& camera : cameras) {
    stream << camera.camera_id << " " << camera.model_name << " " << camera.width << " "
           << camera.height;
    for (const auto& param : camera.params) {
      stream << " " << param;
    }
    stream << "\n";
  }
  return stream.str();
}

inline std::string EncodeImagesText(const std::vector<TestImage>& images) {
  std::ostringstream stream = MakeTextStream();
  stream << "# Image list with two lines of data per image:\n"
         << "#   IMAGE_ID, QW, QX, QY, QZ, TX, TY, TZ, CAMERA_ID, NAME\n"
         << "#   POINTS2D[] as (X, Y, POINT3D_ID)\n";
  for (const auto& image : images) {
    stream << image.image_id;
    for (const auto& value : image.quaternion) {
      stream << " " << value;
    }
    for (const auto& value : image.translation) {
      stream << " " << value;
    }
    stream << " " << image.camera_id << " " << image.name << "\n";
    for (std::size_t index = 0; index < image.observations.size(); ++index) {
      const TestObservation& observation = image.observations[index];
      stream << (index == 0 ? "" : " ") << observation.x << " " << observation.y << " "
             << observation.point_id;
    }
    stream << "\n";
  }
  return stream.str();
}

inline std::string EncodePointsText(const std::vector<TestPoint>& points) {
  std::ostringstream stream = MakeTextStream();
  stream << "# 3D point list with one line of data per point:\n"
         << "#   POINT3D_ID, X, Y, Z, R, G, B, ERROR, TRACK[] as (IMAGE_ID, POINT2D_IDX)\n";
  for (const auto& point : points) {
    stream << point.point_id;
    for (const auto& value : point.position) {
      stream << " " << value;
    }
    for (const auto& value : point.color) {
      stream << " " << static_cast<int>(value);
    }
    stream << " " << point.error;
    for (const auto& element : point.track) {
      stream << " " << element.first << " " << element.second;
    }
    stream << "\n";
  }
  return stream.str();
}

inline void WriteFile(const std::filesystem::path& path, const std::string& bytes) {
  std::ofstream stream(path, std::ios::binary | std::ios::trunc);
  stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

inline std::string ReadFile(const std::filesystem::path& path) {
  std::ifstream stream(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}

inline void WriteBinaryModel(const std::filesystem::path& directory, const TestModel& model) {
  WriteFile(directory / "cameras.bin", EncodeCamerasBinary(model.cameras));
  WriteFile(directory / "images.bin", EncodeImagesBinary(model.images));
  WriteFile(directory / "points3D.bin", EncodePointsBinary(model.points));
}

inline void WriteTextModel(const std::filesystem::path& directory, const TestModel& model) {
  WriteFile(directory / "cameras.txt", EncodeCamerasText(model.cameras));
  WriteFile(directory / "images.txt", EncodeImagesText(model.images));
  WriteFile(directory / "points3D.txt", EncodePointsText(model.points));
}

using ::phase::test_support::ScopedTempDirectory;

}  // namespace phase::core::io::test_support

#endif  // TEST_UNIT_CORE_IO_POSE_MODEL_POSE_MODEL_TEST_SUPPORT_H_

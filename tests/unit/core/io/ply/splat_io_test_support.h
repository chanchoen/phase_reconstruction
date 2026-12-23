#ifndef TEST_UNIT_CORE_IO_PLY_SPLAT_IO_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_IO_PLY_SPLAT_IO_TEST_SUPPORT_H_

#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <system_error>
#include <vector>

#include "domain/splat/gaussian_set.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::io::test_support {

inline domain::splat::GaussianSet GenerateSyntheticGaussianSet(Eigen::Index count, int sh_degree,
                                                               unsigned seed) {
  std::mt19937 engine(seed);
  std::uniform_real_distribution<float> position(-50.0f, 50.0f);
  std::uniform_real_distribution<float> log_scale(-6.0f, 1.0f);
  std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
  std::uniform_real_distribution<float> logit(-5.0f, 5.0f);
  std::uniform_real_distribution<float> dc(-2.0f, 2.0f);
  std::uniform_real_distribution<float> rest(-0.9f, 0.9f);

  domain::splat::GaussianSet gaussians;
  gaussians.set_sh_degree(sh_degree);
  const Eigen::Index sh_columns = 3 * (sh_degree + 1) * (sh_degree + 1);
  gaussians.positions().resize(count, 3);
  gaussians.log_scales().resize(count, 3);
  gaussians.rotations().resize(count, 4);
  gaussians.logit_opacities().resize(count);
  gaussians.sh_coefficients().resize(count, sh_columns);
  for (Eigen::Index row = 0; row < count; ++row) {
    for (int axis = 0; axis < 3; ++axis) {
      gaussians.positions()(row, axis) = position(engine);
      gaussians.log_scales()(row, axis) = log_scale(engine);
    }
    Eigen::Vector4f quaternion;
    do {
      quaternion = Eigen::Vector4f(unit(engine), unit(engine), unit(engine), unit(engine));
    } while (quaternion.norm() < 0.1f);
    quaternion.normalize();
    gaussians.rotations().row(row) = quaternion.transpose();
    gaussians.logit_opacities()(row) = logit(engine);
    for (Eigen::Index column = 0; column < sh_columns; ++column) {
      gaussians.sh_coefficients()(row, column) = column < 3 ? dc(engine) : rest(engine);
    }
  }
  return gaussians;
}

using ::phase::test_support::ScopedTempDirectory;

inline std::vector<char> ReadAllBytes(const std::filesystem::path& path) {
  std::ifstream stream(path, std::ios::binary);
  return std::vector<char>(std::istreambuf_iterator<char>(stream),
                           std::istreambuf_iterator<char>());
}

inline void WriteAllBytes(const std::filesystem::path& path, const std::vector<char>& bytes) {
  std::ofstream stream(path, std::ios::binary | std::ios::trunc);
  stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

}  // namespace phase::core::io::test_support

#endif  // TEST_UNIT_CORE_IO_PLY_SPLAT_IO_TEST_SUPPORT_H_

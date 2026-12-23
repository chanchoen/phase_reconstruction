#ifndef TEST_UNIT_TEST_SUPPORT_SCOPED_TEMP_DIRECTORY_H_
#define TEST_UNIT_TEST_SUPPORT_SCOPED_TEMP_DIRECTORY_H_

#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <system_error>

#include "core/io/path/path_text_converter.h"
#include "core/io/path/text_path_converter.h"

namespace phase::test_support {

class ScopedTempDirectory {
 public:
  ScopedTempDirectory() {
    std::random_device device;
    path_ = std::filesystem::temp_directory_path() /
            ("phase_test_" + std::to_string(device()) + "_" + std::to_string(device()));
    std::filesystem::create_directories(path_);
  }
  explicit ScopedTempDirectory(const std::string& label) {
    std::random_device device;
    path_ = std::filesystem::temp_directory_path() /
            core::io::TextPathConverter::Run(label + " " + std::to_string(device()) + "_" +
                                             std::to_string(device()));
    std::filesystem::create_directories(path_);
  }
  ~ScopedTempDirectory() {
    std::error_code error;
    std::filesystem::remove_all(path_, error);
  }
  ScopedTempDirectory(const ScopedTempDirectory&) = delete;
  ScopedTempDirectory& operator=(const ScopedTempDirectory&) = delete;

  const std::filesystem::path& path() const { return path_; }
  std::string File(const std::string& name) const {
    return core::io::PathTextConverter::Run(path_ / name);
  }
  std::filesystem::path WriteText(const std::filesystem::path& relative_path,
                                  const std::string& text) const {
    const std::filesystem::path path = path_ / relative_path;
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary | std::ios::trunc) << text;
    return path;
  }

 private:
  std::filesystem::path path_;
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_SCOPED_TEMP_DIRECTORY_H_

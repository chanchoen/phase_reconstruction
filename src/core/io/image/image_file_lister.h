#ifndef CORE_IO_IMAGE_IMAGE_FILE_LISTER_H_
#define CORE_IO_IMAGE_IMAGE_FILE_LISTER_H_

#include <filesystem>
#include <string>
#include <vector>

namespace phase::core::io {

class ImageFileLister {
 public:
  static std::vector<std::filesystem::path> Run(const std::filesystem::path& directory);

 private:
  static bool IsImageExtension(const std::filesystem::path& path);
  static bool IsNaturallyBefore(const std::string& left, const std::string& right);
};

}  // namespace phase::core::io

#endif  // CORE_IO_IMAGE_IMAGE_FILE_LISTER_H_

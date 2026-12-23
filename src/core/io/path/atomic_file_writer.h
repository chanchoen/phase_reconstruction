#ifndef CORE_IO_PATH_ATOMIC_FILE_WRITER_H_
#define CORE_IO_PATH_ATOMIC_FILE_WRITER_H_

#include <filesystem>
#include <functional>
#include <string_view>

namespace phase::core::io {

class AtomicFileWriter {
 public:
  static bool Run(const std::filesystem::path& path, std::string_view contents);
  static bool Run(const std::filesystem::path& path,
                  const std::function<bool(const std::filesystem::path&)>& write_temporary);

 private:
  static bool WriteContents(const std::filesystem::path& path, std::string_view contents);
  static bool MoveIntoPlace(const std::filesystem::path& temporary,
                            const std::filesystem::path& path);
  static void RemoveTemporary(const std::filesystem::path& temporary);
};

}  // namespace phase::core::io

#endif  // CORE_IO_PATH_ATOMIC_FILE_WRITER_H_

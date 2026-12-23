#include "core/io/path/atomic_file_writer.h"

#include <fstream>
#include <system_error>

#include "core/io/path/temporary_sibling_path_calculator.h"

namespace phase::core::io {

bool AtomicFileWriter::Run(const std::filesystem::path& path, std::string_view contents) {
  return Run(path, [contents](const std::filesystem::path& temporary) {
    return WriteContents(temporary, contents);
  });
}

bool AtomicFileWriter::Run(
    const std::filesystem::path& path,
    const std::function<bool(const std::filesystem::path&)>& write_temporary) {
  const std::filesystem::path temporary = TemporarySiblingPathCalculator::Run(path);
  bool is_written = false;
  try {
    is_written = write_temporary(temporary);
  } catch (...) {
    RemoveTemporary(temporary);
    throw;
  }
  if (!is_written || !MoveIntoPlace(temporary, path)) {
    RemoveTemporary(temporary);
    return false;
  }
  return true;
}

bool AtomicFileWriter::WriteContents(const std::filesystem::path& path, std::string_view contents) {
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  file.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  file.close();
  return !file.fail();
}

bool AtomicFileWriter::MoveIntoPlace(const std::filesystem::path& temporary,
                                     const std::filesystem::path& path) {
  std::error_code error;
  std::filesystem::rename(temporary, path, error);
  return !error;
}

void AtomicFileWriter::RemoveTemporary(const std::filesystem::path& temporary) {
  std::error_code error;
  std::filesystem::remove(temporary, error);
}

}  // namespace phase::core::io

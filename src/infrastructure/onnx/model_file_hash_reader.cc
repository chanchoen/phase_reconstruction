#include "infrastructure/onnx/model_file_hash_reader.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <system_error>
#include <utility>

#include "common/blake3_calculator.h"
#include "core/io/path/atomic_file_writer.h"
#include "core/io/path/path_text_converter.h"
#include "infrastructure/platform/current_platform.h"

namespace phase::infrastructure::onnx {

ModelFileHashReader::ModelFileHashReader(std::filesystem::path memo_directory)
    : memo_directory_(std::move(memo_directory)) {}

std::string ModelFileHashReader::Read(const std::filesystem::path& path) {
  const std::string key = CalculateKey(path);
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto found = remembered_hashes_.find(key);
    if (found != remembered_hashes_.end()) {
      return found->second;
    }
  }
  const std::filesystem::path memo_path =
      memo_directory_.empty() ? std::filesystem::path()
                              : memo_directory_ / common::Blake3Calculator::Run(key);
  std::optional<std::string> hash = memo_path.empty() ? std::nullopt : ReadMemo(memo_path);
  if (!hash.has_value()) {
    hash = CalculateHash(path);
    if (!memo_path.empty()) {
      WriteMemo(memo_path, *hash);
    }
  }
  const std::lock_guard<std::mutex> lock(mutex_);
  remembered_hashes_[key] = *hash;
  return *hash;
}

std::filesystem::path ModelFileHashReader::DefaultMemoDirectory() {
  const std::optional<std::filesystem::path> cache =
      platform::current::UserCacheDirectoryReader::Run();
  return cache.has_value() ? *cache / kMemoFolder_ : std::filesystem::path();
}

std::string ModelFileHashReader::CalculateKey(const std::filesystem::path& path) {
  std::error_code error;
  const std::filesystem::path absolute = std::filesystem::absolute(path, error);
  const std::uintmax_t size = std::filesystem::file_size(path, error);
  if (error) {
    throw UnreadableModelFile(path);
  }
  const std::filesystem::file_time_type written = std::filesystem::last_write_time(path, error);
  if (error) {
    throw UnreadableModelFile(path);
  }
  return core::io::PathTextConverter::Generic(absolute) + "\n" + std::to_string(size) + "\n" +
         std::to_string(static_cast<long long>(written.time_since_epoch().count()));
}

std::string ModelFileHashReader::CalculateHash(const std::filesystem::path& path) {
  std::ifstream stream(path, std::ios::binary);
  if (!stream) {
    throw UnreadableModelFile(path);
  }
  return common::Blake3Calculator::Run(stream);
}

std::runtime_error ModelFileHashReader::UnreadableModelFile(const std::filesystem::path& path) {
  return std::runtime_error("Cannot read the model file " + core::io::PathTextConverter::Run(path) +
                            ".");
}

std::optional<std::string> ModelFileHashReader::ReadMemo(const std::filesystem::path& memo_path) {
  std::ifstream stream(memo_path, std::ios::binary);
  std::string text;
  if (!stream || !std::getline(stream, text) || !IsHash(text)) {
    return std::nullopt;
  }
  return text;
}

void ModelFileHashReader::WriteMemo(const std::filesystem::path& memo_path,
                                    const std::string& hash) {
  std::error_code error;
  std::filesystem::create_directories(memo_path.parent_path(), error);
  core::io::AtomicFileWriter::Run(memo_path, hash + "\n");
}

bool ModelFileHashReader::IsHash(const std::string& text) {
  return text.size() == 2 * common::Blake3Calculator::kDigestBytes_ &&
         std::all_of(text.begin(), text.end(), [](char character) {
           return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
         });
}

}  // namespace phase::infrastructure::onnx

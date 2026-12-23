#ifndef INFRASTRUCTURE_ONNX_MODEL_FILE_HASH_READER_H_
#define INFRASTRUCTURE_ONNX_MODEL_FILE_HASH_READER_H_

#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>

namespace phase::infrastructure::onnx {

class ModelFileHashReader {
 public:
  explicit ModelFileHashReader(std::filesystem::path memo_directory = DefaultMemoDirectory());

  ModelFileHashReader(const ModelFileHashReader&) = delete;
  ModelFileHashReader& operator=(const ModelFileHashReader&) = delete;

  std::string Read(const std::filesystem::path& path);

  static std::filesystem::path DefaultMemoDirectory();

  static constexpr const char* kMemoFolder_ = "model_hashes";

 private:
  static std::string CalculateKey(const std::filesystem::path& path);
  static std::string CalculateHash(const std::filesystem::path& path);
  static std::optional<std::string> ReadMemo(const std::filesystem::path& memo_path);
  static void WriteMemo(const std::filesystem::path& memo_path, const std::string& hash);
  static bool IsHash(const std::string& text);
  static std::runtime_error UnreadableModelFile(const std::filesystem::path& path);

  const std::filesystem::path memo_directory_;
  std::mutex mutex_;
  std::map<std::string, std::string> remembered_hashes_;
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_MODEL_FILE_HASH_READER_H_

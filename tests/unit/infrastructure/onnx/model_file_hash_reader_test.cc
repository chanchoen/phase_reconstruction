#include "infrastructure/onnx/model_file_hash_reader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include "common/blake3_calculator.h"
#include "onnx_test_support.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::infrastructure::onnx {

using ::phase::test_support::ScopedTempDirectory;

static std::string MemoName(const std::filesystem::path& model) {
  const std::string key = std::filesystem::absolute(model).generic_string() + "\n" +
                          std::to_string(std::filesystem::file_size(model)) + "\n" +
                          std::to_string(static_cast<long long>(
                              std::filesystem::last_write_time(model).time_since_epoch().count()));
  return common::Blake3Calculator::Run(key);
}

TEST(ModelFileHashReader, IsTheBlake3OfTheFile) {
  const ScopedTempDirectory memo;
  EXPECT_EQ(ModelFileHashReader(memo.path()).Read(test_support::IdentityModelPath()),
            test_support::OnnxTestModel::kIdentityModelBlake3_);
}

TEST(ModelFileHashReader, ReadsTheMemoOfAnUnchangedFile) {
  const ScopedTempDirectory folder;
  const std::filesystem::path model = folder.WriteText("model.onnx", "weights");
  const std::filesystem::path memo = folder.path() / "memo";
  std::filesystem::create_directories(memo);
  const std::string planted(64, 'a');
  folder.WriteText(std::filesystem::path("memo") / MemoName(model), planted + "\n");
  EXPECT_EQ(ModelFileHashReader(memo).Read(model), planted);
}

TEST(ModelFileHashReader, WritesTheMemoOfAHashedFile) {
  const ScopedTempDirectory folder;
  const std::filesystem::path model = folder.WriteText("model.onnx", "weights");
  const std::filesystem::path memo = folder.path() / "memo";
  ModelFileHashReader reader(memo);
  const std::string hash = reader.Read(model);
  EXPECT_EQ(hash, common::Blake3Calculator::Run(std::string_view("weights")));
  std::ifstream stream(memo / MemoName(model));
  std::string text;
  ASSERT_TRUE(std::getline(stream, text));
  EXPECT_EQ(text, hash);
}

TEST(ModelFileHashReader, HashesAChangedFileAgain) {
  const ScopedTempDirectory folder;
  const std::filesystem::path model = folder.WriteText("model.onnx", "first");
  const std::filesystem::path memo = folder.path() / "memo";
  ModelFileHashReader reader(memo);
  EXPECT_EQ(reader.Read(model), common::Blake3Calculator::Run(std::string_view("first")));
  folder.WriteText("model.onnx", "second!");
  EXPECT_EQ(reader.Read(model), common::Blake3Calculator::Run(std::string_view("second!")));
}

TEST(ModelFileHashReader, IgnoresAGarbledMemo) {
  const ScopedTempDirectory folder;
  const std::filesystem::path model = folder.WriteText("model.onnx", "weights");
  const std::filesystem::path memo = folder.path() / "memo";
  std::filesystem::create_directories(memo);
  folder.WriteText(std::filesystem::path("memo") / MemoName(model), "not a hash\n");
  EXPECT_EQ(ModelFileHashReader(memo).Read(model),
            common::Blake3Calculator::Run(std::string_view("weights")));
}

TEST(ModelFileHashReader, RemembersAHashWithoutItsMemoFolder) {
  const ScopedTempDirectory folder;
  const std::filesystem::path model = folder.WriteText("model.onnx", "weights");
  const std::filesystem::path memo = folder.path() / "memo";
  ModelFileHashReader reader(memo);
  const std::string hash = reader.Read(model);
  std::filesystem::remove_all(memo);
  EXPECT_EQ(reader.Read(model), hash);
  EXPECT_FALSE(std::filesystem::exists(memo));
}

TEST(ModelFileHashReader, ThrowsForAMissingFile) {
  EXPECT_THROW(ModelFileHashReader(std::filesystem::path()).Read("/nonexistent/model.onnx"),
               std::runtime_error);
}

}  // namespace phase::infrastructure::onnx

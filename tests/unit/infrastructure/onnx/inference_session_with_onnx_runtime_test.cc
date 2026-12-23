#include "infrastructure/onnx/inference_session_with_onnx_runtime.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "onnx_test_support.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::infrastructure::onnx {

static std::unique_ptr<InferenceSessionWithOnnxRuntime> LoadIdentity(
    const std::vector<std::string>& providers) {
  InferenceSessionOptions options;
  options.set_execution_providers(providers);
  ModelFileHashReader hash_reader{std::filesystem::path()};
  return std::make_unique<InferenceSessionWithOnnxRuntime>(
      std::make_shared<OnnxEnvironment>(OnnxEnvironmentSettings{}), hash_reader,
      test_support::IdentityModelPath(), options);
}

struct IdentityInputs {
  std::vector<float> floats = {1.0f, 2.0f, 3.0f, 4.0f};
  std::vector<std::int64_t> float_shape = {1, 4};
  std::vector<std::uint16_t> halves = {0x3C00, 0x3C00, 0x3C00, 0x3C00};
  std::vector<std::int64_t> integers = {1, 2, 3};

  std::vector<NamedInferenceTensor> Tensors() const {
    return {{"values_f32", InferenceTensor::View<float>(floats, float_shape)},
            {"values_f16", InferenceTensor::View<std::uint16_t>(halves, {2, 2})},
            {"values_i64", InferenceTensor::View<std::int64_t>(integers, {3})}};
  }
};

TEST(InferenceSessionWithOnnxRuntime, DescribesTheModelsInputsAndOutputs) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session = LoadIdentity({"cpu"});
  ASSERT_EQ(session->inputs().size(), 3u);
  EXPECT_EQ(session->inputs()[0].name(), "values_f32");
  EXPECT_EQ(session->inputs()[0].element_type(), InferenceElementType::kFloat32);
  EXPECT_EQ(session->inputs()[0].shape(), (std::vector<std::int64_t>{-1, 4}));
  EXPECT_EQ(session->inputs()[1].name(), "values_f16");
  EXPECT_EQ(session->inputs()[1].element_type(), InferenceElementType::kFloat16);
  EXPECT_EQ(session->inputs()[1].shape(), (std::vector<std::int64_t>{2, 2}));
  EXPECT_EQ(session->inputs()[2].element_type(), InferenceElementType::kInt64);
  ASSERT_EQ(session->outputs().size(), 3u);
  EXPECT_EQ(session->outputs()[0].name(), "out_f32");
  EXPECT_EQ(session->outputs()[2].name(), "out_i64");
  EXPECT_EQ(session->outputs()[2].shape(), (std::vector<std::int64_t>{3}));
}

TEST(InferenceSessionWithOnnxRuntime, ReadsTheModelMetadata) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session = LoadIdentity({"cpu"});
  EXPECT_EQ(session->metadata().size(), 2u);
  EXPECT_EQ(session->metadata().at("phasetransition.contract_version"), "test-1");
  EXPECT_EQ(session->metadata().at("phasetransition.model_id"), "identity");
}

TEST(InferenceSessionWithOnnxRuntime, ResolvesTheRequestedProvidersWithCpuLast) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session = LoadIdentity({"coreml", "cpu"});
#if defined(__APPLE__)
  EXPECT_EQ(session->execution_providers(), (std::vector<std::string>{"coreml", "cpu"}));
  EXPECT_TRUE(session->skipped_execution_providers().empty());
#else
  EXPECT_EQ(session->execution_providers(), (std::vector<std::string>{"cpu"}));
  ASSERT_EQ(session->skipped_execution_providers().size(), 1u);
  EXPECT_EQ(session->skipped_execution_providers()[0], "coreml: not in this ONNX Runtime build");
#endif
}

TEST(InferenceSessionWithOnnxRuntime, FallsBackToCpuForUnknownProviders) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session =
      LoadIdentity({"tensorrt", "cuda"});
  EXPECT_EQ(session->execution_providers(), (std::vector<std::string>{"cpu"}));
  EXPECT_EQ(session->skipped_execution_providers().size(), 2u);
}

#if defined(PHASE_HAS_DML_EXECUTION_PROVIDER)
TEST(InferenceSessionWithOnnxRuntime, RunsOnTheHighPerformanceAdapterWithDirectMl) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session = LoadIdentity({"dml", "cpu"});
  ASSERT_EQ(session->execution_providers(), (std::vector<std::string>{"dml", "cpu"}))
      << (session->skipped_execution_providers().empty()
              ? std::string()
              : session->skipped_execution_providers().front());
  EXPECT_FALSE(session->execution_device().empty());
  IdentityInputs inputs;
  inputs.floats = {1.0f, -2.5f, 3.25f, 0.0f};
  inputs.float_shape = {1, 4};
  const std::vector<InferenceTensor> outputs = session->Run(inputs.Tensors(), {"out_f32"});
  ASSERT_EQ(outputs.size(), 1u);
  const std::span<const float> result = outputs[0].values<float>();
  EXPECT_TRUE(std::equal(result.begin(), result.end(), inputs.floats.begin(), inputs.floats.end()));
}
#endif

TEST(InferenceSessionWithOnnxRuntime, CpuSessionsNameNoDevice) {
  EXPECT_TRUE(LoadIdentity({"cpu"})->execution_device().empty());
}

TEST(InferenceSessionWithOnnxRuntime, RunsFloat32WithADynamicBatch) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session = LoadIdentity({"cpu"});
  IdentityInputs inputs;
  inputs.floats = {1.0f, -2.5f, 3.25f, 0.0f, 5.0f, 6.0f, -7.0f, 8.5f};
  inputs.float_shape = {2, 4};
  const std::vector<InferenceTensor> outputs = session->Run(inputs.Tensors(), {"out_f32"});
  ASSERT_EQ(outputs.size(), 1u);
  EXPECT_EQ(outputs[0].element_type(), InferenceElementType::kFloat32);
  EXPECT_EQ(outputs[0].shape(), (std::vector<std::int64_t>{2, 4}));
  const std::span<const float> result = outputs[0].values<float>();
  EXPECT_TRUE(std::equal(result.begin(), result.end(), inputs.floats.begin(), inputs.floats.end()));
}

TEST(InferenceSessionWithOnnxRuntime, FixesANamedDimensionWhenAsked) {
  InferenceSessionOptions options;
  options.set_execution_providers({"cpu"});
  options.fixed_dimensions()["batch"] = 2;
  ModelFileHashReader hash_reader{std::filesystem::path()};
  const InferenceSessionWithOnnxRuntime session(
      std::make_shared<OnnxEnvironment>(OnnxEnvironmentSettings{}), hash_reader,
      test_support::IdentityModelPath(), options);
  EXPECT_EQ(session.inputs()[0].shape(), (std::vector<std::int64_t>{2, 4}));
}

TEST(InferenceSessionWithOnnxRuntime, RunsFloat16AndInt64) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session = LoadIdentity({"cpu"});
  IdentityInputs inputs;
  inputs.halves = {0x3C00, 0xC000, 0x3800, 0x7BFF};
  inputs.integers = {-3, 0, 1LL << 40};
  const std::vector<InferenceTensor> outputs =
      session->Run(inputs.Tensors(), {"out_i64", "out_f16"});
  ASSERT_EQ(outputs.size(), 2u);
  const std::span<const std::int64_t> integer_result = outputs[0].values<std::int64_t>();
  EXPECT_TRUE(std::equal(integer_result.begin(), integer_result.end(), inputs.integers.begin(),
                         inputs.integers.end()));
  EXPECT_EQ(outputs[1].element_type(), InferenceElementType::kFloat16);
  const std::span<const std::uint16_t> half_result = outputs[1].values<std::uint16_t>();
  EXPECT_TRUE(std::equal(half_result.begin(), half_result.end(), inputs.halves.begin(),
                         inputs.halves.end()));
}

TEST(InferenceSessionWithOnnxRuntime, RunsOnCoreMlWhereItExists) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session = LoadIdentity({"coreml", "cpu"});
  IdentityInputs inputs;
  inputs.floats = {0.25f, 0.5f, 0.75f, 1.0f};
  const std::vector<InferenceTensor> outputs = session->Run(inputs.Tensors(), {});
  ASSERT_EQ(outputs.size(), 3u);
  const std::span<const float> result = outputs[0].values<float>();
  EXPECT_TRUE(std::equal(result.begin(), result.end(), inputs.floats.begin(), inputs.floats.end()));
  const std::span<const std::uint16_t> half_result = outputs[1].values<std::uint16_t>();
  EXPECT_TRUE(std::equal(half_result.begin(), half_result.end(), inputs.halves.begin(),
                         inputs.halves.end()));
}

struct MatMulAddModel {
  static constexpr std::int64_t kSize_ = 64;
  static constexpr std::int64_t kRows_ = 8;
  static constexpr std::uintmax_t kWeightBytes_ = kSize_ * kSize_ * sizeof(float);

  static float Weight(std::int64_t row, std::int64_t column) {
    return static_cast<float>((row * kSize_ + column) % 7 - 3) / 8.0f;
  }
  static float Bias(std::int64_t column) {
    return -1.0f + 2.0f * static_cast<float>(column) / static_cast<float>(kSize_ - 1);
  }
};

static std::uintmax_t LargestCoreMlProgramSize(const std::filesystem::path& cache_directory) {
  std::uintmax_t largest = 0;
  for (const auto& entry : std::filesystem::recursive_directory_iterator(cache_directory)) {
    if (entry.path().filename() == "model.mil") {
      largest = std::max(largest, entry.file_size());
    }
  }
  return largest;
}

static std::uintmax_t RunMatMulAddOnCoreMl(bool is_matmul_add_fusion) {
  const phase::test_support::ScopedTempDirectory cache("phase_coreml_matmul_add");
  InferenceSessionOptions options;
  options.set_execution_providers({"coreml", "cpu"});
  options.set_compiled_model_cache_directory(cache.path());
  options.set_is_coreml_matmul_add_fusion(is_matmul_add_fusion);
  ModelFileHashReader hash_reader{std::filesystem::path()};
  InferenceSessionWithOnnxRuntime session(
      std::make_shared<OnnxEnvironment>(OnnxEnvironmentSettings{}), hash_reader,
      test_support::MatMulAddModelPath(), options);
  if (session.execution_providers().front() != "coreml") {
    return 0;
  }
  const std::vector<float> values(MatMulAddModel::kRows_ * MatMulAddModel::kSize_, 1.0f);
  const std::vector<InferenceTensor> outputs = session.Run(
      {{"values",
        InferenceTensor::View<float>(values, {1, MatMulAddModel::kRows_, MatMulAddModel::kSize_})}},
      {});
  const std::span<const float> result = outputs[0].values<float>();
  for (std::int64_t column = 0; column < MatMulAddModel::kSize_; ++column) {
    float expected = MatMulAddModel::Bias(column);
    for (std::int64_t row = 0; row < MatMulAddModel::kSize_; ++row) {
      expected += MatMulAddModel::Weight(row, column);
    }
    EXPECT_NEAR(result[static_cast<std::size_t>(column)], expected, 1e-2f);
  }
  return LargestCoreMlProgramSize(cache.path());
}

TEST(InferenceSessionWithOnnxRuntime, KeepsAFusableCoreMlWeightOutOfTheProgramTextWhenAsked) {
  const std::uintmax_t fused = RunMatMulAddOnCoreMl(true);
  if (fused == 0) {
    GTEST_SKIP() << "CoreML is not available here.";
  }
  const std::uintmax_t unfused = RunMatMulAddOnCoreMl(false);
  EXPECT_GT(fused, MatMulAddModel::kWeightBytes_);
  EXPECT_LT(unfused, MatMulAddModel::kWeightBytes_);
}

TEST(InferenceSessionWithOnnxRuntime, KeysTheCoreMlCacheByTheFixedDimensionsAndTheFusion) {
  const phase::test_support::ScopedTempDirectory cache("phase_coreml_cache_key");
  const std::shared_ptr<OnnxEnvironment> environment =
      std::make_shared<OnnxEnvironment>(OnnxEnvironmentSettings{});
  ModelFileHashReader hash_reader{std::filesystem::path()};
  std::vector<std::string> first_providers;
  for (const std::int64_t batch : {1, 2}) {
    InferenceSessionOptions options;
    options.set_execution_providers({"coreml", "cpu"});
    options.set_compiled_model_cache_directory(cache.path());
    options.fixed_dimensions()["batch"] = batch;
    const InferenceSessionWithOnnxRuntime session(environment, hash_reader,
                                                  test_support::IdentityModelPath(), options);
    first_providers.push_back(session.execution_providers().front());
  }
  if (first_providers.front() != "coreml") {
    GTEST_SKIP() << "CoreML is not available here.";
  }
  const std::filesystem::path runtime = cache.path() / OnnxEnvironment::runtime_version();
  EXPECT_TRUE(std::filesystem::is_directory(runtime / "batch1_matmul_add_fused"));
  EXPECT_TRUE(std::filesystem::is_directory(runtime / "batch2_matmul_add_fused"));
}

TEST(InferenceSessionWithOnnxRuntime, EmptyOutputNamesReturnEveryOutputInModelOrder) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session = LoadIdentity({"cpu"});
  const IdentityInputs inputs;
  const std::vector<InferenceTensor> outputs = session->Run(inputs.Tensors(), {});
  ASSERT_EQ(outputs.size(), 3u);
  EXPECT_EQ(outputs[0].element_type(), InferenceElementType::kFloat32);
  EXPECT_EQ(outputs[1].element_type(), InferenceElementType::kFloat16);
  EXPECT_EQ(outputs[2].element_type(), InferenceElementType::kInt64);
}

TEST(InferenceSessionWithOnnxRuntime, RejectsUnknownMissingOrRepeatedNames) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session = LoadIdentity({"cpu"});
  const IdentityInputs inputs;
  std::vector<NamedInferenceTensor> unknown = inputs.Tensors();
  unknown.push_back({"missing", unknown[0].tensor()});
  EXPECT_THROW(session->Run(unknown, {}), std::invalid_argument);
  EXPECT_THROW(session->Run(inputs.Tensors(), {"missing"}), std::invalid_argument);
  std::vector<NamedInferenceTensor> incomplete = inputs.Tensors();
  incomplete.pop_back();
  EXPECT_THROW(session->Run(incomplete, {}), std::invalid_argument);
  std::vector<NamedInferenceTensor> repeated = inputs.Tensors();
  repeated.push_back(repeated[0]);
  EXPECT_THROW(session->Run(repeated, {}), std::invalid_argument);
}

TEST(InferenceSessionWithOnnxRuntime, RejectsTensorsOfAnotherTypeOrShape) {
  const std::unique_ptr<InferenceSessionWithOnnxRuntime> session = LoadIdentity({"cpu"});
  const IdentityInputs inputs;
  const std::vector<std::int64_t> integers = {1, 2, 3, 4};
  std::vector<NamedInferenceTensor> wrong_type = inputs.Tensors();
  wrong_type[0].set_tensor(InferenceTensor::View<std::int64_t>(integers, {1, 4}));
  EXPECT_THROW(session->Run(wrong_type, {}), std::invalid_argument);
  std::vector<NamedInferenceTensor> wrong_rank = inputs.Tensors();
  wrong_rank[0].set_tensor(InferenceTensor::View<float>(inputs.floats, {4}));
  EXPECT_THROW(session->Run(wrong_rank, {}), std::invalid_argument);
  std::vector<NamedInferenceTensor> wrong_size = inputs.Tensors();
  wrong_size[0].set_tensor(InferenceTensor::View<float>(inputs.floats, {2, 2}));
  EXPECT_THROW(session->Run(wrong_size, {}), std::invalid_argument);
}

TEST(InferenceSessionWithOnnxRuntime, RejectsAMissingFileAndAnInvalidModel) {
  InferenceSessionOptions options;
  const std::shared_ptr<OnnxEnvironment> environment =
      std::make_shared<OnnxEnvironment>(OnnxEnvironmentSettings{});
  ModelFileHashReader hash_reader{std::filesystem::path()};
  EXPECT_THROW(
      InferenceSessionWithOnnxRuntime(environment, hash_reader, "/nonexistent/model.onnx", options),
      std::invalid_argument);
  const std::filesystem::path garbage =
      std::filesystem::temp_directory_path() / "phase_onnx_session_test_garbage.onnx";
  {
    std::ofstream file(garbage, std::ios::binary);
    file << "not an onnx model";
  }
  EXPECT_THROW(InferenceSessionWithOnnxRuntime(environment, hash_reader, garbage, options),
               std::runtime_error);
  std::filesystem::remove(garbage);
}

}  // namespace phase::infrastructure::onnx

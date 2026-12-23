#ifndef TEST_UNIT_INFRASTRUCTURE_DEPTH_DEPTH_ANYTHING_TEST_SUPPORT_H_
#define TEST_UNIT_INFRASTRUCTURE_DEPTH_DEPTH_ANYTHING_TEST_SUPPORT_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "infrastructure/onnx/inference_runtime.h"
#include "infrastructure/onnx/inference_session.h"

namespace phase::infrastructure::depth::test_support {

struct DepthAnythingStub {
  static constexpr const char* kModelFile_ = "depth_anything_3_small.onnx";
  static constexpr const char* kSha256_ = "0123abcd";
  static constexpr float kConfidence_ = 0.75f;
  static constexpr float kCodeScale_ = 1.0f / 255.0f;
};

inline void WriteStubExport(const std::filesystem::path& directory,
                            const std::string& contract = "depth_anything_v1",
                            const std::string& model_id = "depth_anything_3_small") {
  std::filesystem::create_directories(directory);
  std::ofstream(directory / DepthAnythingStub::kModelFile_) << "stub";
  std::ofstream(directory / "manifest.json")
      << "{\"schema\": \"phasetransition.model_export_manifest/1\", \"model_id\": \"" << model_id
      << "\", \"contract\": \"" << contract << "\", \"files\": [{\"file\": \""
      << DepthAnythingStub::kModelFile_ << "\", \"sha256\": \"" << DepthAnythingStub::kSha256_
      << "\"}]}";
}

class FakeDepthSession final : public onnx::InferenceSession {
 public:
  const std::vector<onnx::InferenceTensorInfo>& inputs() const override { return infos_; }
  const std::vector<onnx::InferenceTensorInfo>& outputs() const override { return infos_; }
  const std::map<std::string, std::string>& metadata() const override { return metadata_; }
  const std::vector<std::string>& execution_providers() const override { return providers_; }
  std::string execution_device() const override { return std::string(); }
  std::vector<std::string> skipped_execution_providers() const override { return {}; }
  std::string model_fingerprint() const override { return std::string(); }

  std::vector<onnx::InferenceTensor> Run(const std::vector<onnx::NamedInferenceTensor>& inputs,
                                         const std::vector<std::string>& output_names) override {
    input_names_.push_back(inputs.front().name());
    output_names_ = output_names;
    const onnx::InferenceTensor& image = inputs.front().tensor();
    input_shapes_.push_back(image.shape());
    const std::size_t view_count = static_cast<std::size_t>(image.shape()[0]);
    const std::size_t channel_count = static_cast<std::size_t>(image.shape()[1]);
    const std::size_t plane_size =
        static_cast<std::size_t>(image.shape()[2]) * static_cast<std::size_t>(image.shape()[3]);
    const std::span<const float> pixels = image.values<float>();
    std::vector<float> depth(view_count * plane_size);
    for (std::size_t view_index = 0; view_index < view_count; ++view_index) {
      for (std::size_t pixel_index = 0; pixel_index < plane_size; ++pixel_index) {
        depth[view_index * plane_size + pixel_index] =
            pixels[view_index * channel_count * plane_size] + static_cast<float>(pixel_index);
      }
    }
    const std::vector<std::int64_t> shape = {image.shape()[0], image.shape()[2], image.shape()[3]};
    return {
        onnx::InferenceTensor::Own<float>(std::move(depth), shape),
        onnx::InferenceTensor::Own<float>(
            std::vector<float>(view_count * plane_size, DepthAnythingStub::kConfidence_), shape)};
  }

  const std::vector<std::vector<std::int64_t>>& input_shapes() const { return input_shapes_; }
  const std::vector<std::string>& input_names() const { return input_names_; }
  const std::vector<std::string>& output_names() const { return output_names_; }

 private:
  std::vector<onnx::InferenceTensorInfo> infos_;
  std::map<std::string, std::string> metadata_;
  std::vector<std::string> providers_;
  std::vector<std::vector<std::int64_t>> input_shapes_;
  std::vector<std::string> input_names_;
  std::vector<std::string> output_names_;
};

class RecordingInferenceRuntime final : public onnx::InferenceRuntime {
 public:
  std::string version() const override { return "recording"; }
  std::vector<std::string> available_execution_providers() const override { return {}; }
  std::vector<std::string> default_execution_providers() const override { return {}; }
  std::shared_ptr<onnx::InferenceSession> Load(
      const std::filesystem::path& model_path,
      const onnx::InferenceSessionOptions& options) override {
    model_paths_.push_back(model_path);
    fixed_dimensions_.push_back(options.fixed_dimensions());
    options_.push_back(options);
    sessions_.push_back(std::make_shared<FakeDepthSession>());
    return sessions_.back();
  }

  const std::vector<std::filesystem::path>& model_paths() const { return model_paths_; }
  const std::vector<std::map<std::string, std::int64_t>>& fixed_dimensions() const {
    return fixed_dimensions_;
  }
  const std::vector<onnx::InferenceSessionOptions>& options() const { return options_; }
  const std::vector<std::shared_ptr<FakeDepthSession>>& sessions() const { return sessions_; }

 private:
  std::vector<std::filesystem::path> model_paths_;
  std::vector<std::map<std::string, std::int64_t>> fixed_dimensions_;
  std::vector<onnx::InferenceSessionOptions> options_;
  std::vector<std::shared_ptr<FakeDepthSession>> sessions_;
};

}  // namespace phase::infrastructure::depth::test_support

#endif  // TEST_UNIT_INFRASTRUCTURE_DEPTH_DEPTH_ANYTHING_TEST_SUPPORT_H_

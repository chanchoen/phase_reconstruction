#ifndef INFRASTRUCTURE_ONNX_INFERENCE_SESSION_H_
#define INFRASTRUCTURE_ONNX_INFERENCE_SESSION_H_

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace phase::infrastructure::onnx {

enum class InferenceElementType { kFloat32, kFloat16, kInt64, kBool };

class InferenceTensorInfo {
 public:
  const std::string& name() const;
  void set_name(const std::string& name);
  InferenceElementType element_type() const;
  void set_element_type(InferenceElementType element_type);
  const std::vector<std::int64_t>& shape() const;
  std::vector<std::int64_t>& shape();
  void set_shape(const std::vector<std::int64_t>& shape);

 private:
  std::string name_;
  InferenceElementType element_type_ = InferenceElementType::kFloat32;
  std::vector<std::int64_t> shape_;
};

class InferenceTensor {
 public:
  std::int64_t element_count() const;

  template <typename T>
  std::span<const T> values() const {
    if (ElementTypeOf<T>() != element_type_) {
      throw std::invalid_argument("The tensor's element type differs from the requested one.");
    }
    return std::span<const T>(static_cast<const T*>(data_), byte_size_ / sizeof(T));
  }

  template <typename T>
  static InferenceTensor View(std::span<const T> values, std::vector<std::int64_t> shape) {
    RequireElementCount(shape, values.size());
    InferenceTensor tensor;
    tensor.element_type_ = ElementTypeOf<T>();
    tensor.shape_ = std::move(shape);
    tensor.data_ = values.data();
    tensor.byte_size_ = values.size() * sizeof(T);
    return tensor;
  }

  template <typename T>
  static InferenceTensor Own(std::vector<T> values, std::vector<std::int64_t> shape) {
    static_assert(!std::is_same_v<T, bool>, "std::vector<bool> is not contiguous");
    RequireElementCount(shape, values.size());
    std::shared_ptr<std::vector<T>> storage = std::make_shared<std::vector<T>>(std::move(values));
    InferenceTensor tensor = View<T>(std::span<const T>(*storage), std::move(shape));
    tensor.owner_ = std::move(storage);
    return tensor;
  }

  template <typename T>
  static constexpr InferenceElementType ElementTypeOf() {
    if constexpr (std::is_same_v<T, float>) {
      return InferenceElementType::kFloat32;
    } else if constexpr (std::is_same_v<T, std::uint16_t>) {
      return InferenceElementType::kFloat16;
    } else if constexpr (std::is_same_v<T, std::int64_t>) {
      return InferenceElementType::kInt64;
    } else {
      static_assert(std::is_same_v<T, bool>, "unsupported inference element type");
      return InferenceElementType::kBool;
    }
  }

  static std::size_t ElementByteSize(InferenceElementType element_type);
  static std::int64_t ElementCount(const std::vector<std::int64_t>& shape);
  InferenceElementType element_type() const;
  void set_element_type(InferenceElementType element_type);
  const std::vector<std::int64_t>& shape() const;
  std::vector<std::int64_t>& shape();
  void set_shape(const std::vector<std::int64_t>& shape);
  const void* data() const;
  void set_data(const void* data);
  std::size_t byte_size() const;
  void set_byte_size(std::size_t byte_size);
  const std::shared_ptr<const void>& owner() const;
  void set_owner(std::shared_ptr<const void> owner);

 private:
  static void RequireElementCount(const std::vector<std::int64_t>& shape, std::size_t count);

  InferenceElementType element_type_ = InferenceElementType::kFloat32;
  std::vector<std::int64_t> shape_;
  const void* data_ = nullptr;
  std::size_t byte_size_ = 0;
  std::shared_ptr<const void> owner_;
};

class NamedInferenceTensor {
 public:
  NamedInferenceTensor() = default;
  NamedInferenceTensor(const std::string& name, const InferenceTensor& tensor);
  const std::string& name() const;
  const InferenceTensor& tensor() const;
  void set_name(const std::string& name);
  void set_tensor(const InferenceTensor& tensor);

 private:
  std::string name_;
  InferenceTensor tensor_;
};

class InferenceSession {
 public:
  virtual ~InferenceSession() = default;

  virtual const std::vector<InferenceTensorInfo>& inputs() const = 0;
  virtual const std::vector<InferenceTensorInfo>& outputs() const = 0;
  virtual const std::map<std::string, std::string>& metadata() const = 0;
  virtual const std::vector<std::string>& execution_providers() const = 0;
  virtual std::string execution_device() const = 0;
  virtual std::vector<std::string> skipped_execution_providers() const = 0;
  virtual std::string model_fingerprint() const = 0;
  virtual std::vector<InferenceTensor> Run(const std::vector<NamedInferenceTensor>& inputs,
                                           const std::vector<std::string>& output_names) = 0;

 protected:
  InferenceSession() = default;
  InferenceSession(const InferenceSession&) = default;
  InferenceSession& operator=(const InferenceSession&) = default;
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_INFERENCE_SESSION_H_

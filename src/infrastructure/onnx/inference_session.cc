#include "infrastructure/onnx/inference_session.h"

#include <stdexcept>
#include <utility>

namespace phase::infrastructure::onnx {

std::int64_t InferenceTensor::element_count() const {
  return ElementCount(shape_);
}

std::size_t InferenceTensor::ElementByteSize(InferenceElementType element_type) {
  switch (element_type) {
    case InferenceElementType::kFloat32:
      return sizeof(float);
    case InferenceElementType::kFloat16:
      return sizeof(std::uint16_t);
    case InferenceElementType::kInt64:
      return sizeof(std::int64_t);
    case InferenceElementType::kBool:
      return sizeof(bool);
  }
  return 0;
}

std::int64_t InferenceTensor::ElementCount(const std::vector<std::int64_t>& shape) {
  std::int64_t count = 1;
  for (const auto& dimension : shape) {
    if (dimension < 0) {
      return -1;
    }
    count *= dimension;
  }
  return count;
}

void InferenceTensor::RequireElementCount(const std::vector<std::int64_t>& shape,
                                          std::size_t count) {
  const std::int64_t expected = ElementCount(shape);
  if (expected < 0 || static_cast<std::size_t>(expected) != count) {
    throw std::invalid_argument("The tensor shape does not match its number of elements.");
  }
}

InferenceElementType InferenceTensor::element_type() const {
  return element_type_;
}

void InferenceTensor::set_element_type(InferenceElementType element_type) {
  element_type_ = element_type;
}

const std::vector<std::int64_t>& InferenceTensor::shape() const {
  return shape_;
}

std::vector<std::int64_t>& InferenceTensor::shape() {
  return shape_;
}

void InferenceTensor::set_shape(const std::vector<std::int64_t>& shape) {
  shape_ = shape;
}

const void* InferenceTensor::data() const {
  return data_;
}

void InferenceTensor::set_data(const void* data) {
  data_ = data;
}

std::size_t InferenceTensor::byte_size() const {
  return byte_size_;
}

void InferenceTensor::set_byte_size(std::size_t byte_size) {
  byte_size_ = byte_size;
}

const std::shared_ptr<const void>& InferenceTensor::owner() const {
  return owner_;
}

void InferenceTensor::set_owner(std::shared_ptr<const void> owner) {
  owner_ = std::move(owner);
}

const std::string& InferenceTensorInfo::name() const {
  return name_;
}

void InferenceTensorInfo::set_name(const std::string& name) {
  name_ = name;
}

InferenceElementType InferenceTensorInfo::element_type() const {
  return element_type_;
}

void InferenceTensorInfo::set_element_type(InferenceElementType element_type) {
  element_type_ = element_type;
}

const std::vector<std::int64_t>& InferenceTensorInfo::shape() const {
  return shape_;
}

std::vector<std::int64_t>& InferenceTensorInfo::shape() {
  return shape_;
}

void InferenceTensorInfo::set_shape(const std::vector<std::int64_t>& shape) {
  shape_ = shape;
}

NamedInferenceTensor::NamedInferenceTensor(const std::string& name, const InferenceTensor& tensor)
    : name_(name), tensor_(tensor) {}

const std::string& NamedInferenceTensor::name() const {
  return name_;
}

const InferenceTensor& NamedInferenceTensor::tensor() const {
  return tensor_;
}

void NamedInferenceTensor::set_name(const std::string& name) {
  name_ = name;
}

void NamedInferenceTensor::set_tensor(const InferenceTensor& tensor) {
  tensor_ = tensor;
}

}  // namespace phase::infrastructure::onnx

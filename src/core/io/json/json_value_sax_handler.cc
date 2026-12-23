#include "core/io/json/json_value_sax_handler.h"

#include <utility>

namespace phase::core::io {

JsonValueSaxHandler::JsonValueSaxHandler(RepeatedKeys repeated_keys)
    : repeated_keys_(repeated_keys) {}

bool JsonValueSaxHandler::null() {
  return Add(JsonValue());
}

bool JsonValueSaxHandler::boolean(bool value) {
  return Add(JsonValue::Boolean(value));
}

bool JsonValueSaxHandler::number_integer(number_integer_t value) {
  return AddNumber(static_cast<double>(value));
}

bool JsonValueSaxHandler::number_unsigned(number_unsigned_t value) {
  return AddNumber(static_cast<double>(value));
}

bool JsonValueSaxHandler::number_float(number_float_t value, const string_t&) {
  return AddNumber(static_cast<double>(value));
}

bool JsonValueSaxHandler::string(string_t& value) {
  return Add(JsonValue::String(std::move(value)));
}

bool JsonValueSaxHandler::binary(binary_t&) {
  failure_ = "binary values are not JSON";
  return false;
}

bool JsonValueSaxHandler::start_object(std::size_t) {
  return Open(JsonValue::Kind::kObject);
}

bool JsonValueSaxHandler::key(string_t& value) {
  if (IsRepeatedKey(value)) {
    failure_ = "member '" + value + "' appears more than once";
    return false;
  }
  key_ = std::move(value);
  return true;
}

bool JsonValueSaxHandler::end_object() {
  return Close();
}

bool JsonValueSaxHandler::start_array(std::size_t) {
  return Open(JsonValue::Kind::kArray);
}

bool JsonValueSaxHandler::end_array() {
  return Close();
}

bool JsonValueSaxHandler::parse_error(std::size_t position, const std::string&,
                                      const nlohmann::json::exception& error) {
  failure_ =
      Reason(error.what()) + " (at byte " + std::to_string(position > 0 ? position - 1 : 0) + ")";
  return false;
}

JsonValue JsonValueSaxHandler::TakeRoot() {
  return std::move(root_);
}

bool JsonValueSaxHandler::AddNumber(double number) {
  return Add(JsonValue::Number(number));
}

bool JsonValueSaxHandler::Add(JsonValue value) {
  Place(std::move(value));
  return true;
}

bool JsonValueSaxHandler::Open(JsonValue::Kind kind) {
  if (open_.size() >= kMaxDepth_) {
    failure_ = "arrays and objects nest more than " + std::to_string(kMaxDepth_) + " deep";
    return false;
  }
  JsonValue container;
  container.set_kind(kind);
  open_.push_back(Place(std::move(container)));
  return true;
}

bool JsonValueSaxHandler::Close() {
  open_.pop_back();
  return true;
}

JsonValue* JsonValueSaxHandler::Place(JsonValue value) {
  if (open_.empty()) {
    root_ = std::move(value);
    return &root_;
  }
  JsonValue* const container = open_.back();
  if (container->kind() == JsonValue::Kind::kArray) {
    std::vector<JsonValue>& elements = container->elements();
    elements.push_back(std::move(value));
    return &elements.back();
  }
  std::vector<std::pair<std::string, JsonValue>>& members = container->members();
  members.emplace_back(std::move(key_), std::move(value));
  key_.clear();
  return &members.back().second;
}

bool JsonValueSaxHandler::IsRepeatedKey(const std::string& key) const {
  return repeated_keys_ == RepeatedKeys::kReject && open_.back()->Find(key) != nullptr;
}

std::string JsonValueSaxHandler::Reason(const std::string& what) {
  std::string reason = what;
  if (reason.starts_with(kExceptionPrefix_)) {
    ErasePrefixThrough(kExceptionNameEnd_, &reason);
  }
  if (reason.starts_with(kParseErrorPrefix_)) {
    ErasePrefixThrough(kParseErrorPositionEnd_, &reason);
  }
  return reason;
}

void JsonValueSaxHandler::ErasePrefixThrough(std::string_view separator, std::string* text) {
  const std::size_t separator_begin = text->find(separator);
  if (separator_begin != std::string::npos) {
    text->erase(0, separator_begin + separator.size());
  }
}

const std::string& JsonValueSaxHandler::failure() const {
  return failure_;
}

}  // namespace phase::core::io

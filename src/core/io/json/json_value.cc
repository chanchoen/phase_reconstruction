#include "core/io/json/json_value.h"

#include <stdexcept>

namespace phase::core::io {

JsonValue JsonValue::Null() {
  return JsonValue{};
}

JsonValue JsonValue::Boolean(bool value) {
  JsonValue result;
  result.kind_ = Kind::kBoolean;
  result.boolean_ = value;
  return result;
}

JsonValue JsonValue::Number(double value) {
  JsonValue result;
  result.kind_ = Kind::kNumber;
  result.number_ = value;
  return result;
}

JsonValue JsonValue::Count(std::size_t value) {
  return Number(static_cast<double>(value));
}

JsonValue JsonValue::String(std::string value) {
  JsonValue result;
  result.kind_ = Kind::kString;
  result.text_ = std::move(value);
  return result;
}

JsonValue JsonValue::Array() {
  JsonValue result;
  result.kind_ = Kind::kArray;
  return result;
}

JsonValue JsonValue::Object() {
  JsonValue result;
  result.kind_ = Kind::kObject;
  return result;
}

JsonValue JsonValue::StringArray(const std::vector<std::string>& values) {
  JsonValue result = Array();
  for (const auto& value : values) {
    result.elements_.push_back(String(value));
  }
  return result;
}

bool JsonValue::is_null() const {
  return kind_ == Kind::kNull;
}

bool JsonValue::is_boolean() const {
  return kind_ == Kind::kBoolean;
}

bool JsonValue::is_number() const {
  return kind_ == Kind::kNumber;
}

bool JsonValue::is_string() const {
  return kind_ == Kind::kString;
}

bool JsonValue::is_array() const {
  return kind_ == Kind::kArray;
}

bool JsonValue::is_object() const {
  return kind_ == Kind::kObject;
}

const JsonValue* JsonValue::Find(std::string_view key) const {
  if (kind_ != Kind::kObject) {
    return nullptr;
  }
  for (const auto& member : members_) {
    if (member.first == key) {
      return &member.second;
    }
  }
  return nullptr;
}

JsonValue& JsonValue::Set(std::string key, JsonValue value) {
  if (kind_ != Kind::kObject) {
    throw std::logic_error("JsonValue::Set needs an object.");
  }
  for (auto& member : members_) {
    if (member.first == key) {
      member.second = std::move(value);
      return member.second;
    }
  }
  members_.emplace_back(std::move(key), std::move(value));
  return members_.back().second;
}

JsonValue& JsonValue::Append(JsonValue value) {
  if (kind_ != Kind::kArray) {
    throw std::logic_error("JsonValue::Append needs an array.");
  }
  elements_.push_back(std::move(value));
  return elements_.back();
}

void JsonValue::Remove(std::string_view key) {
  for (std::size_t index = 0; index < members_.size(); ++index) {
    if (members_[index].first == key) {
      members_.erase(members_.begin() + static_cast<std::ptrdiff_t>(index));
      return;
    }
  }
}

bool JsonValue::operator==(const JsonValue& other) const {
  if (kind_ != other.kind_) {
    return false;
  }
  switch (kind_) {
    case Kind::kNull:
      return true;
    case Kind::kBoolean:
      return boolean_ == other.boolean_;
    case Kind::kNumber:
      return number_ == other.number_;
    case Kind::kString:
      return text_ == other.text_;
    case Kind::kArray:
      return elements_ == other.elements_;
    case Kind::kObject: {
      if (members_.size() != other.members_.size()) {
        return false;
      }
      for (const auto& member : members_) {
        const JsonValue* counterpart = other.Find(member.first);
        if (counterpart == nullptr || !(*counterpart == member.second)) {
          return false;
        }
      }
      return true;
    }
  }
  return false;
}

JsonValue::Kind JsonValue::kind() const {
  return kind_;
}

void JsonValue::set_kind(Kind kind) {
  kind_ = kind;
}

bool JsonValue::boolean() const {
  return boolean_;
}

void JsonValue::set_boolean(bool boolean) {
  boolean_ = boolean;
}

double JsonValue::number() const {
  return number_;
}

void JsonValue::set_number(double number) {
  number_ = number;
}

const std::string& JsonValue::text() const {
  return text_;
}

void JsonValue::set_text(const std::string& text) {
  text_ = text;
}

const std::vector<JsonValue>& JsonValue::elements() const {
  return elements_;
}

std::vector<JsonValue>& JsonValue::elements() {
  return elements_;
}

void JsonValue::set_elements(const std::vector<JsonValue>& elements) {
  elements_ = elements;
}

const std::vector<std::pair<std::string, JsonValue>>& JsonValue::members() const {
  return members_;
}

std::vector<std::pair<std::string, JsonValue>>& JsonValue::members() {
  return members_;
}

void JsonValue::set_members(const std::vector<std::pair<std::string, JsonValue>>& members) {
  members_ = members;
}

}  // namespace phase::core::io

#ifndef CORE_IO_JSON_JSON_VALUE_H_
#define CORE_IO_JSON_JSON_VALUE_H_

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace phase::core::io {

class JsonValue {
 public:
  enum class Kind { kNull, kBoolean, kNumber, kString, kArray, kObject };

  static JsonValue Null();
  static JsonValue Boolean(bool value);
  static JsonValue Number(double value);
  static JsonValue Count(std::size_t value);
  static JsonValue String(std::string value);
  static JsonValue Array();
  static JsonValue Object();
  static JsonValue StringArray(const std::vector<std::string>& values);

  bool is_null() const;
  bool is_boolean() const;
  bool is_number() const;
  bool is_string() const;
  bool is_array() const;
  bool is_object() const;

  const JsonValue* Find(std::string_view key) const;
  JsonValue& Set(std::string key, JsonValue value);
  JsonValue& Append(JsonValue value);
  void Remove(std::string_view key);

  bool operator==(const JsonValue& other) const;

  Kind kind() const;
  void set_kind(Kind kind);
  bool boolean() const;
  void set_boolean(bool boolean);
  double number() const;
  void set_number(double number);
  const std::string& text() const;
  void set_text(const std::string& text);
  const std::vector<JsonValue>& elements() const;
  std::vector<JsonValue>& elements();
  void set_elements(const std::vector<JsonValue>& elements);
  const std::vector<std::pair<std::string, JsonValue>>& members() const;
  std::vector<std::pair<std::string, JsonValue>>& members();
  void set_members(const std::vector<std::pair<std::string, JsonValue>>& members);

 private:
  Kind kind_ = Kind::kNull;
  bool boolean_ = false;
  double number_ = 0.0;
  std::string text_;
  std::vector<JsonValue> elements_;
  std::vector<std::pair<std::string, JsonValue>> members_;
};

}  // namespace phase::core::io

#endif  // CORE_IO_JSON_JSON_VALUE_H_

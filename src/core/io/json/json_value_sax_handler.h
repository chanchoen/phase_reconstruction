#ifndef CORE_IO_JSON_JSON_VALUE_SAX_HANDLER_H_
#define CORE_IO_JSON_JSON_VALUE_SAX_HANDLER_H_

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "core/io/json/json_value.h"
#include "wrapped_external/json_include.h"

namespace phase::core::io {

class JsonValueSaxHandler : public nlohmann::json_sax<nlohmann::json> {
 public:
  enum class RepeatedKeys { kAccept, kReject };

  explicit JsonValueSaxHandler(RepeatedKeys repeated_keys);

  bool null() override;
  bool boolean(bool value) override;
  bool number_integer(number_integer_t value) override;
  bool number_unsigned(number_unsigned_t value) override;
  bool number_float(number_float_t value, const string_t& text) override;
  bool string(string_t& value) override;
  bool binary(binary_t& value) override;
  bool start_object(std::size_t elements) override;
  bool key(string_t& value) override;
  bool end_object() override;
  bool start_array(std::size_t elements) override;
  bool end_array() override;
  bool parse_error(std::size_t position, const std::string& last_token,
                   const nlohmann::json::exception& error) override;

  JsonValue TakeRoot();
  const std::string& failure() const;

 private:
  bool AddNumber(double number);
  bool Add(JsonValue value);
  bool Open(JsonValue::Kind kind);
  bool Close();
  JsonValue* Place(JsonValue value);
  bool IsRepeatedKey(const std::string& key) const;
  static std::string Reason(const std::string& what);
  static void ErasePrefixThrough(std::string_view separator, std::string* text);

  static constexpr std::size_t kMaxDepth_ = 64;
  static constexpr std::string_view kExceptionPrefix_ = "[json.exception.";
  static constexpr std::string_view kExceptionNameEnd_ = "] ";
  static constexpr std::string_view kParseErrorPrefix_ = "parse error";
  static constexpr std::string_view kParseErrorPositionEnd_ = ": ";

  RepeatedKeys repeated_keys_ = RepeatedKeys::kAccept;
  JsonValue root_;
  std::vector<JsonValue*> open_;
  std::string key_;
  std::string failure_;
};

}  // namespace phase::core::io

#endif  // CORE_IO_JSON_JSON_VALUE_SAX_HANDLER_H_

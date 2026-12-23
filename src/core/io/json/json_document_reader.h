#ifndef CORE_IO_JSON_JSON_DOCUMENT_READER_H_
#define CORE_IO_JSON_JSON_DOCUMENT_READER_H_

#include <optional>
#include <string>
#include <string_view>

#include "core/io/json/json_value.h"

namespace phase::core::io {

class JsonValueSaxHandler;

class JsonDocumentReader {
 public:
  static std::optional<JsonValue> Run(std::string_view text);
  static std::optional<JsonValue> RunStrict(std::string_view text, std::string* failure);

 private:
  static std::optional<JsonValue> Parse(std::string_view text, JsonValueSaxHandler* handler,
                                        std::string* failure);
};

}  // namespace phase::core::io

#endif  // CORE_IO_JSON_JSON_DOCUMENT_READER_H_

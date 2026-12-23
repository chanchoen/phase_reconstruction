#include "core/io/json/json_document_reader.h"

#include "core/io/json/json_value_sax_handler.h"
#include "wrapped_external/json_include.h"

namespace phase::core::io {

std::optional<JsonValue> JsonDocumentReader::Run(std::string_view text) {
  JsonValueSaxHandler handler(JsonValueSaxHandler::RepeatedKeys::kAccept);
  std::string failure;
  return Parse(text, &handler, &failure);
}

std::optional<JsonValue> JsonDocumentReader::RunStrict(std::string_view text,
                                                       std::string* failure) {
  JsonValueSaxHandler handler(JsonValueSaxHandler::RepeatedKeys::kReject);
  return Parse(text, &handler, failure);
}

std::optional<JsonValue> JsonDocumentReader::Parse(std::string_view text,
                                                   JsonValueSaxHandler* handler,
                                                   std::string* failure) {
  const char* const begin = text.data();
  const char* const end = text.data() + text.size();
  if (!nlohmann::json::sax_parse(begin, end, handler)) {
    *failure =
        handler->failure().empty() ? std::string("the text is not JSON") : handler->failure();
    return std::nullopt;
  }
  return handler->TakeRoot();
}

}  // namespace phase::core::io

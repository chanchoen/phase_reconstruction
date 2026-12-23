#ifndef CORE_IO_POSE_MODEL_POSE_MODEL_TEXT_TOKEN_PARSER_H_
#define CORE_IO_POSE_MODEL_POSE_MODEL_TEXT_TOKEN_PARSER_H_

#include <charconv>
#include <cstddef>
#include <optional>
#include <sstream>
#include <string_view>
#include <system_error>
#include <vector>

namespace phase::core::io {

class PoseModelTextTokenParser {
 public:
  PoseModelTextTokenParser();

  static std::string_view Trim(std::string_view text);
  static bool IsDataLine(std::string_view line);
  static std::vector<std::string_view> Tokenize(std::string_view line);
  template <typename Unsigned>
  static std::optional<Unsigned> ParseUnsigned(std::string_view token);
  template <typename Unsigned>
  static bool AreUnsigned(const std::vector<std::string_view>& tokens, std::size_t begin);

  std::optional<double> ParseDouble(std::string_view token);
  std::optional<std::vector<double>> ParseDoubles(const std::vector<std::string_view>& tokens,
                                                  std::size_t begin, std::size_t end);

 private:
  static constexpr std::string_view kWhitespace_ = " \t\r\n\v\f";
  static constexpr char kCommentPrefix_ = '#';

  std::istringstream parser_;
};

template <typename Unsigned>
std::optional<Unsigned> PoseModelTextTokenParser::ParseUnsigned(std::string_view token) {
  const char* end = token.data() + token.size();
  Unsigned value = 0;
  const std::from_chars_result parsed = std::from_chars(token.data(), end, value);
  if (parsed.ec != std::errc() || parsed.ptr != end) {
    return std::nullopt;
  }
  return value;
}

template <typename Unsigned>
bool PoseModelTextTokenParser::AreUnsigned(const std::vector<std::string_view>& tokens,
                                           std::size_t begin) {
  for (std::size_t index = begin; index < tokens.size(); ++index) {
    if (!ParseUnsigned<Unsigned>(tokens[index])) {
      return false;
    }
  }
  return true;
}

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_POSE_MODEL_TEXT_TOKEN_PARSER_H_

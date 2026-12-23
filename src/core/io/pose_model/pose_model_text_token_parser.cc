#include "core/io/pose_model/pose_model_text_token_parser.h"

#include <cmath>
#include <locale>
#include <string>

namespace phase::core::io {

PoseModelTextTokenParser::PoseModelTextTokenParser() {
  parser_.imbue(std::locale::classic());
}

std::string_view PoseModelTextTokenParser::Trim(std::string_view text) {
  const std::size_t begin = text.find_first_not_of(kWhitespace_);
  if (begin == std::string_view::npos) {
    return std::string_view();
  }
  const std::size_t end = text.find_last_not_of(kWhitespace_);
  return text.substr(begin, end - begin + 1);
}

bool PoseModelTextTokenParser::IsDataLine(std::string_view line) {
  return !line.empty() && line.front() != kCommentPrefix_;
}

std::vector<std::string_view> PoseModelTextTokenParser::Tokenize(std::string_view line) {
  std::vector<std::string_view> tokens;
  std::size_t position = 0;
  while (position < line.size()) {
    const std::size_t begin = line.find_first_not_of(kWhitespace_, position);
    if (begin == std::string_view::npos) {
      break;
    }
    std::size_t end = line.find_first_of(kWhitespace_, begin);
    if (end == std::string_view::npos) {
      end = line.size();
    }
    tokens.push_back(line.substr(begin, end - begin));
    position = end;
  }
  return tokens;
}

std::optional<double> PoseModelTextTokenParser::ParseDouble(std::string_view token) {
  parser_.clear();
  parser_.str(std::string(token));
  double value = 0.0;
  parser_ >> value;
  if (parser_.fail() || parser_.peek() != std::char_traits<char>::eof() || !std::isfinite(value)) {
    return std::nullopt;
  }
  return value;
}

std::optional<std::vector<double>> PoseModelTextTokenParser::ParseDoubles(
    const std::vector<std::string_view>& tokens, std::size_t begin, std::size_t end) {
  std::vector<double> values;
  values.reserve(end - begin);
  for (std::size_t index = begin; index < end; ++index) {
    const std::optional<double> value = ParseDouble(tokens[index]);
    if (!value) {
      return std::nullopt;
    }
    values.push_back(*value);
  }
  return values;
}

}  // namespace phase::core::io

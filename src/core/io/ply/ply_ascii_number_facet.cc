#include "core/io/ply/ply_ascii_number_facet.h"

#include <cctype>
#include <charconv>
#include <limits>
#include <system_error>

#include "core/io/text/lower_case_text_converter.h"

namespace phase::core::io {

template <typename Integer>
PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::GetInteger(iter_type in, iter_type end,
                                                               std::ios_base::iostate* state,
                                                               Integer* value) {
  std::string token;
  in = ReadToken(in, end, state, &token);
  const std::string_view digits = WithoutPlusSign(token);
  const char* const digits_end = digits.data() + digits.size();
  Integer parsed = 0;
  const std::from_chars_result result = std::from_chars(digits.data(), digits_end, parsed);
  if (token.empty() || (*state & std::ios_base::failbit) || result.ec != std::errc() ||
      result.ptr != digits_end) {
    *state |= std::ios_base::failbit;
    *value = 0;
    return in;
  }
  *value = parsed;
  return in;
}

template <typename Real>
PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::GetReal(iter_type in, iter_type end,
                                                            std::ios_base::iostate* state,
                                                            Real* value) {
  std::string token;
  in = ReadToken(in, end, state, &token);
  const std::optional<double> parsed = ParseReal(token);
  if (!parsed || (*state & std::ios_base::failbit)) {
    *state |= std::ios_base::failbit;
    *value = 0;
    return in;
  }
  *value = static_cast<Real>(*parsed);
  return in;
}

PlyAsciiNumberFacet::PlyAsciiNumberFacet(std::size_t references) : std::num_get<char>(references) {}

PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::do_get(iter_type in, iter_type end,
                                                           std::ios_base&,
                                                           std::ios_base::iostate& state,
                                                           long& value) const {
  return GetInteger(in, end, &state, &value);
}

PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::do_get(iter_type in, iter_type end,
                                                           std::ios_base&,
                                                           std::ios_base::iostate& state,
                                                           long long& value) const {
  return GetInteger(in, end, &state, &value);
}

PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::do_get(iter_type in, iter_type end,
                                                           std::ios_base&,
                                                           std::ios_base::iostate& state,
                                                           unsigned short& value) const {
  return GetInteger(in, end, &state, &value);
}

PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::do_get(iter_type in, iter_type end,
                                                           std::ios_base&,
                                                           std::ios_base::iostate& state,
                                                           unsigned int& value) const {
  return GetInteger(in, end, &state, &value);
}

PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::do_get(iter_type in, iter_type end,
                                                           std::ios_base&,
                                                           std::ios_base::iostate& state,
                                                           unsigned long& value) const {
  return GetInteger(in, end, &state, &value);
}

PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::do_get(iter_type in, iter_type end,
                                                           std::ios_base&,
                                                           std::ios_base::iostate& state,
                                                           unsigned long long& value) const {
  return GetInteger(in, end, &state, &value);
}

PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::do_get(iter_type in, iter_type end,
                                                           std::ios_base&,
                                                           std::ios_base::iostate& state,
                                                           float& value) const {
  return GetReal(in, end, &state, &value);
}

PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::do_get(iter_type in, iter_type end,
                                                           std::ios_base&,
                                                           std::ios_base::iostate& state,
                                                           double& value) const {
  return GetReal(in, end, &state, &value);
}

PlyAsciiNumberFacet::iter_type PlyAsciiNumberFacet::ReadToken(iter_type in, iter_type end,
                                                              std::ios_base::iostate* state,
                                                              std::string* token) {
  while (in != end && std::isspace(static_cast<unsigned char>(*in)) == 0) {
    if (token->size() == kMaxTokenLength_) {
      *state |= std::ios_base::failbit;
      return in;
    }
    token->push_back(*in);
    ++in;
  }
  if (in == end) {
    *state |= std::ios_base::eofbit;
  }
  return in;
}

std::optional<double> PlyAsciiNumberFacet::ParseReal(std::string_view token) {
  if (token.empty()) {
    return std::nullopt;
  }
  const std::string lowered = LowerCaseTextConverter::Run(token);
  std::string_view body = lowered;
  const bool is_negative = body.front() == '-';
  if (body.front() == '-' || body.front() == '+') {
    body.remove_prefix(1);
  }
  if (body == "nan") {
    return std::numeric_limits<double>::quiet_NaN();
  }
  if (body == "inf" || body == "infinity") {
    return is_negative ? -std::numeric_limits<double>::infinity()
                       : std::numeric_limits<double>::infinity();
  }
  thread_local std::istringstream parser = ClassicParser();
  parser.clear();
  parser.str(lowered);
  double value = 0.0;
  parser >> value;
  if (parser.fail() || parser.peek() != std::char_traits<char>::eof()) {
    return std::nullopt;
  }
  return value;
}

std::string_view PlyAsciiNumberFacet::WithoutPlusSign(std::string_view token) {
  if (token.size() > 1 && token[0] == '+' && token[1] != '+' && token[1] != '-') {
    token.remove_prefix(1);
  }
  return token;
}

std::istringstream PlyAsciiNumberFacet::ClassicParser() {
  std::istringstream parser;
  parser.imbue(std::locale::classic());
  return parser;
}

}  // namespace phase::core::io

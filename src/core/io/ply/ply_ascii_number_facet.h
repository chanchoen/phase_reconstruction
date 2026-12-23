#ifndef CORE_IO_PLY_PLY_ASCII_NUMBER_FACET_H_
#define CORE_IO_PLY_PLY_ASCII_NUMBER_FACET_H_

#include <cstddef>
#include <ios>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

namespace phase::core::io {

class PlyAsciiNumberFacet : public std::num_get<char> {
 public:
  explicit PlyAsciiNumberFacet(std::size_t references = 0);

 protected:
  using std::num_get<char>::do_get;

  iter_type do_get(iter_type in, iter_type end, std::ios_base& stream,
                   std::ios_base::iostate& state, long& value) const override;
  iter_type do_get(iter_type in, iter_type end, std::ios_base& stream,
                   std::ios_base::iostate& state, long long& value) const override;
  iter_type do_get(iter_type in, iter_type end, std::ios_base& stream,
                   std::ios_base::iostate& state, unsigned short& value) const override;
  iter_type do_get(iter_type in, iter_type end, std::ios_base& stream,
                   std::ios_base::iostate& state, unsigned int& value) const override;
  iter_type do_get(iter_type in, iter_type end, std::ios_base& stream,
                   std::ios_base::iostate& state, unsigned long& value) const override;
  iter_type do_get(iter_type in, iter_type end, std::ios_base& stream,
                   std::ios_base::iostate& state, unsigned long long& value) const override;
  iter_type do_get(iter_type in, iter_type end, std::ios_base& stream,
                   std::ios_base::iostate& state, float& value) const override;
  iter_type do_get(iter_type in, iter_type end, std::ios_base& stream,
                   std::ios_base::iostate& state, double& value) const override;

 private:
  template <typename Integer>
  static iter_type GetInteger(iter_type in, iter_type end, std::ios_base::iostate* state,
                              Integer* value);
  template <typename Real>
  static iter_type GetReal(iter_type in, iter_type end, std::ios_base::iostate* state, Real* value);
  static iter_type ReadToken(iter_type in, iter_type end, std::ios_base::iostate* state,
                             std::string* token);
  static std::optional<double> ParseReal(std::string_view token);
  static std::string_view WithoutPlusSign(std::string_view token);
  static std::istringstream ClassicParser();

  static constexpr std::size_t kMaxTokenLength_ = 128;
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_PLY_ASCII_NUMBER_FACET_H_

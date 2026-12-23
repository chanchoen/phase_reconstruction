#include "core/io/image/image_file_lister.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <limits>
#include <string_view>
#include <system_error>

#include "core/io/path/path_text_converter.h"
#include "core/io/text/lower_case_text_converter.h"

namespace phase::core::io {

std::vector<std::filesystem::path> ImageFileLister::Run(const std::filesystem::path& directory) {
  std::vector<std::filesystem::path> paths;
  std::error_code error;
  if (!std::filesystem::is_directory(directory, error)) {
    return paths;
  }
  for (const auto& entry : std::filesystem::directory_iterator(directory)) {
    if (entry.is_regular_file() && IsImageExtension(entry.path())) {
      paths.push_back(entry.path());
    }
  }
  std::sort(paths.begin(), paths.end(),
            [](const std::filesystem::path& left, const std::filesystem::path& right) {
              return IsNaturallyBefore(PathTextConverter::Run(left.filename()),
                                       PathTextConverter::Run(right.filename()));
            });
  if (paths.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
    paths.clear();
  }
  return paths;
}

bool ImageFileLister::IsImageExtension(const std::filesystem::path& path) {
  const std::string extension =
      LowerCaseTextConverter::Run(PathTextConverter::Run(path.extension()));
  return extension == ".png" || extension == ".jpg" || extension == ".jpeg";
}

bool ImageFileLister::IsNaturallyBefore(const std::string& left, const std::string& right) {
  std::size_t left_at = 0;
  std::size_t right_at = 0;
  while (left_at < left.size() && right_at < right.size()) {
    const bool left_digit = std::isdigit(static_cast<unsigned char>(left[left_at])) != 0;
    const bool right_digit = std::isdigit(static_cast<unsigned char>(right[right_at])) != 0;
    if (left_digit && right_digit) {
      std::size_t left_end = left_at;
      while (left_end < left.size() && std::isdigit(static_cast<unsigned char>(left[left_end]))) {
        ++left_end;
      }
      std::size_t right_end = right_at;
      while (right_end < right.size() &&
             std::isdigit(static_cast<unsigned char>(right[right_end]))) {
        ++right_end;
      }
      std::size_t left_significant = left_at;
      while (left_significant + 1 < left_end && left[left_significant] == '0') {
        ++left_significant;
      }
      std::size_t right_significant = right_at;
      while (right_significant + 1 < right_end && right[right_significant] == '0') {
        ++right_significant;
      }
      const std::string_view left_number(left.data() + left_significant,
                                         left_end - left_significant);
      const std::string_view right_number(right.data() + right_significant,
                                          right_end - right_significant);
      if (left_number.size() != right_number.size()) {
        return left_number.size() < right_number.size();
      }
      if (left_number != right_number) {
        return left_number < right_number;
      }
      left_at = left_end;
      right_at = right_end;
      continue;
    }
    if (left[left_at] != right[right_at]) {
      return left[left_at] < right[right_at];
    }
    ++left_at;
    ++right_at;
  }
  if ((left.size() - left_at) != (right.size() - right_at)) {
    return (left.size() - left_at) < (right.size() - right_at);
  }
  return left < right;
}

}  // namespace phase::core::io

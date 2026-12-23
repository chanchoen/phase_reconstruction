#ifndef APPS_CLI_CLI_OPTIONS_READER_H_
#define APPS_CLI_CLI_OPTIONS_READER_H_

#include <string>
#include <vector>

#include "apps/cli/cli_options.h"

namespace phase::apps::cli {

// The parsed command line, or the reason it is not one.
class CliOptionsReading {
 public:
  const CliOptions& options() const;
  CliOptions& options();
  const std::string& error() const;
  void set_error(const std::string& error);

 private:
  CliOptions options_;
  std::string error_;
};

// phase_reconstruction <command> [--option value ...]; the usage text lists every option.
class CliOptionsReader {
 public:
  static CliOptionsReading Run(const std::vector<std::string>& arguments);
  static std::string UsageText();

 private:
  static bool ReadCommand(const std::string& word, CliOptions* options);
  static bool ReadOption(const std::string& name, const std::string& value, CliOptions* options,
                         std::string* error);
  static bool ReadNumber(const std::string& name, const std::string& value, double* number,
                         std::string* error);
  static std::string CheckRequired(const CliOptions& options);
};

}  // namespace phase::apps::cli

#endif  // APPS_CLI_CLI_OPTIONS_READER_H_

#ifndef APPS_CLI_CLI_APP_H_
#define APPS_CLI_CLI_APP_H_

#include <string>
#include <vector>

#include "apps/cli/cli_options.h"

namespace phase::apps::cli {

// Runs one command of phase_reconstruction and prints what it did; returns the process exit code.
class CliApp {
 public:
  static int Run(const std::vector<std::string>& arguments);

 private:
  static void Extract(const CliOptions& options);
  static void Solve(const CliOptions& options);
  static void Depth(const CliOptions& options);
  static void Train(const CliOptions& options);
  static void RunAll(const CliOptions& options);
};

}  // namespace phase::apps::cli

#endif  // APPS_CLI_CLI_APP_H_

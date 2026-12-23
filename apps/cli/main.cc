#include <string>
#include <vector>

#include "apps/cli/cli_app.h"

int main(int argc, char** argv) {
  std::vector<std::string> arguments;
  for (int index = 1; index < argc; ++index) {
    arguments.emplace_back(argv[index]);
  }
  return phase::apps::cli::CliApp::Run(arguments);
}

#include "infrastructure/logging/log_sink_with_console.h"

#include <gtest/gtest.h>

#include <iostream>
#include <sstream>
#include <streambuf>

#include "domain/log/log_message.h"

namespace phase::infrastructure::logging {

TEST(LogSinkWithConsole, InfoGoesToStandardOutputAndProblemsToStandardError) {
  std::ostringstream out;
  std::ostringstream err;
  std::streambuf* const old_out = std::cout.rdbuf(out.rdbuf());
  std::streambuf* const old_err = std::cerr.rdbuf(err.rdbuf());
  LogSinkWithConsole sink;
  domain::log::LogMessage info;
  info.set_level(domain::log::LogLevel::kInfo);
  info.set_area("viewer");
  info.set_text("Loaded the scene");
  domain::log::LogMessage error;
  error.set_level(domain::log::LogLevel::kError);
  error.set_area("viewer");
  error.set_text("phase_viewer: error: no file");
  sink.Write(info);
  sink.Write(error);
  std::cout.rdbuf(old_out);
  std::cerr.rdbuf(old_err);
  EXPECT_EQ(out.str(), "Loaded the scene\n");
  EXPECT_EQ(err.str(), "phase_viewer: error: no file\n");
}

}  // namespace phase::infrastructure::logging

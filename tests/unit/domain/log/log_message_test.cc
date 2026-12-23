#include "domain/log/log_message.h"

#include <gtest/gtest.h>

namespace phase::domain::log {

TEST(LogMessageTest, StartsAsAnEmptyInfoMessage) {
  LogMessage message;
  EXPECT_EQ(message.level(), LogLevel::kInfo);
  EXPECT_TRUE(message.area().empty());
  EXPECT_TRUE(message.text().empty());
}

TEST(LogMessageTest, KeepsTheFieldsItIsGiven) {
  LogMessage message;
  message.set_level(LogLevel::kError);
  message.set_area("graph");
  message.set_text("node failed");
  EXPECT_EQ(message.level(), LogLevel::kError);
  EXPECT_EQ(message.area(), "graph");
  EXPECT_EQ(message.text(), "node failed");
}

TEST(LogMessageTest, NeedsAnAreaButNotAText) {
  LogMessage message;
  EXPECT_FALSE(message.IsValid()) << "an empty area names no source";
  message.set_area("graph");
  EXPECT_TRUE(message.IsValid());
  message.set_text("");
  EXPECT_TRUE(message.IsValid()) << "an empty text is still a message";
}

}  // namespace phase::domain::log

#include "common/logging.hpp"

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

namespace common::log {
namespace {

class LoggingTest : public ::testing::Test {
 protected:
  void SetUp() override {
    previous_ = setSink(
        [this](Level level, std::string_view message) { lines_.emplace_back(level, message); });
  }
  void TearDown() override { setSink(previous_); }

  std::vector<std::pair<Level, std::string>> lines_;

 private:
  Sink previous_;
};

TEST_F(LoggingTest, JoinsArgumentsIntoOneLine) {
  warn("dropped ", 3, " packets");

  ASSERT_EQ(lines_.size(), 1);
  EXPECT_EQ(lines_[0], (std::pair<Level, std::string>{Level::kWarning, "dropped 3 packets"}));
}

TEST_F(LoggingTest, EachFunctionUsesItsLevel) {
  debug("d");
  info("i");
  warn("w");
  error("e");

  ASSERT_EQ(lines_.size(), 4);
  EXPECT_EQ(lines_[0].first, Level::kDebug);
  EXPECT_EQ(lines_[1].first, Level::kInfo);
  EXPECT_EQ(lines_[2].first, Level::kWarning);
  EXPECT_EQ(lines_[3].first, Level::kError);
}

}  // namespace
}  // namespace common::log

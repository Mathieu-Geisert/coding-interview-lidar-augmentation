#include "common/logging.hpp"

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

namespace common {
namespace {

TEST(LoggingTest, StreamsOneLineToTheSink) {
  std::vector<std::pair<LogLevel, std::string>> lines;
  const LogSink previous = setLogSink(
      [&lines](LogLevel level, std::string_view message) { lines.emplace_back(level, message); });

  LOG(kWarning) << "dropped " << 3 << " packets";

  setLogSink(previous);
  ASSERT_EQ(lines.size(), 1);
  EXPECT_EQ(lines[0].first, LogLevel::kWarning);
  EXPECT_EQ(lines[0].second, "dropped 3 packets");
}

}  // namespace
}  // namespace common

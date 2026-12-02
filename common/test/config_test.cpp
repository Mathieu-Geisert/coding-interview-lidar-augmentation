#include "common/config.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace common {
namespace {

TEST(ConfigTest, ParsesTypedValues) {
  const Config config = Config::fromString(R"(
    # A comment.
    flag: true
    count: 42
    negative: -7
    ratio: 0.25
    name:  lidar_front
    names: a, b ,c
  )");

  EXPECT_TRUE(config.get<bool>("flag"));
  EXPECT_EQ(config.get<int>("count"), 42);
  EXPECT_EQ(config.get<int>("negative"), -7);
  EXPECT_DOUBLE_EQ(config.get<double>("ratio"), 0.25);
  EXPECT_EQ(config.get<std::string>("name"), "lidar_front");
  EXPECT_EQ(config.get<std::vector<std::string>>("names"),
            (std::vector<std::string>{"a", "b", "c"}));
}

TEST(ConfigTest, EmptyListHasNoItems) {
  const Config config = Config::fromString("names:");
  EXPECT_TRUE(config.get<std::vector<std::string>>("names").empty());
}

TEST(ConfigTest, MissingKeyThrows) {
  const Config config = Config::fromString("count: 1");
  EXPECT_THROW(config.get<int>("other"), ConfigError);
}

TEST(ConfigTest, InvalidValueThrows) {
  const Config config = Config::fromString("count: 12abc\nflag: yes");
  EXPECT_THROW(config.get<int>("count"), ConfigError);
  EXPECT_THROW(config.get<bool>("flag"), ConfigError);
}

TEST(ConfigTest, GetOrFallsBackOnlyWhenMissing) {
  const Config config = Config::fromString("count: oops");
  EXPECT_EQ(config.getOr("other", 3), 3);
  EXPECT_THROW(config.getOr("count", 3), ConfigError);
}

TEST(ConfigTest, MalformedLineThrows) {
  EXPECT_THROW(Config::fromString("count = 1"), ConfigError);
  EXPECT_THROW(Config::fromString(": 1"), ConfigError);
}

TEST(ConfigTest, DuplicateKeyThrows) {
  EXPECT_THROW(Config::fromString("count: 1\ncount: 2"), ConfigError);
}

TEST(ConfigTest, ScopedKeepsOnlyPrefixedKeys) {
  const Config config = Config::fromString(R"(
    dropout.probability: 0.1
    dropout_extra.probability: 0.9
    flip.probability: 0.5
  )");

  const Config scoped = config.scoped("dropout");

  EXPECT_DOUBLE_EQ(scoped.get<double>("probability"), 0.1);
  EXPECT_FALSE(config.scoped("dropout_extra").contains("dropout.probability"));
  EXPECT_FALSE(scoped.contains("flip.probability"));
}

TEST(ConfigTest, ReadsFile) {
  const std::filesystem::path path =
      std::filesystem::path(::testing::TempDir()) / "config_test_reads_file.cfg";
  std::ofstream(path) << "count: 5\n";

  EXPECT_EQ(Config::fromFile(path).get<int>("count"), 5);
}

TEST(ConfigTest, MissingFileThrows) {
  EXPECT_THROW(Config::fromFile("/does/not/exist.cfg"), ConfigError);
}

}  // namespace
}  // namespace common

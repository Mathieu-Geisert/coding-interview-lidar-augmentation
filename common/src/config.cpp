#include "common/config.hpp"

#include <fstream>
#include <sstream>

namespace common {

Config Config::fromFile(const std::filesystem::path& path) {
  std::ifstream file(path);
  if (!file) {
    throw ConfigError("Config: cannot open '" + path.string() + "'");
  }
  std::ostringstream content;
  content << file.rdbuf();
  return fromString(content.view());
}

Config Config::fromString(std::string_view text) {
  Config config;
  std::size_t line_number = 0;
  while (!text.empty()) {
    ++line_number;
    const std::size_t line_end = text.find('\n');
    const std::string_view line = detail::trim(text.substr(0, line_end));
    text = line_end == std::string_view::npos ? std::string_view{} : text.substr(line_end + 1);

    if (line.empty() || line.front() == '#') {
      continue;
    }
    const std::size_t separator = line.find(':');
    const std::string_view key = separator == std::string_view::npos
                                     ? std::string_view{}
                                     : detail::trim(line.substr(0, separator));
    if (key.empty()) {
      throw ConfigError("Config: line " + std::to_string(line_number) +
                        " is not a 'key: value' entry");
    }
    const std::string_view value = detail::trim(line.substr(separator + 1));
    if (!config.entries_.emplace(std::string(key), std::string(value)).second) {
      throw ConfigError("Config: duplicate key '" + std::string(key) + "' on line " +
                        std::to_string(line_number));
    }
  }
  return config;
}

bool Config::contains(std::string_view key) const { return find(key) != nullptr; }

Config Config::scoped(std::string_view prefix) const {
  const std::string full_prefix = std::string(prefix) + '.';
  Config scoped_config;
  for (auto it = entries_.lower_bound(full_prefix);
       it != entries_.end() && it->first.starts_with(full_prefix); ++it) {
    scoped_config.entries_.emplace(it->first.substr(full_prefix.size()), it->second);
  }
  return scoped_config;
}

const std::string* Config::find(std::string_view key) const {
  const auto it = entries_.find(key);
  return it == entries_.end() ? nullptr : &it->second;
}

namespace detail {

std::string_view trim(std::string_view text) {
  constexpr std::string_view kWhitespace = " \t\r\n";
  const std::size_t first = text.find_first_not_of(kWhitespace);
  if (first == std::string_view::npos) {
    return {};
  }
  const std::size_t last = text.find_last_not_of(kWhitespace);
  return text.substr(first, last - first + 1);
}

std::vector<std::string_view> splitList(std::string_view text) {
  std::vector<std::string_view> items;
  if (trim(text).empty()) {
    return items;
  }
  while (true) {
    const std::size_t comma = text.find(',');
    items.push_back(trim(text.substr(0, comma)));
    if (comma == std::string_view::npos) {
      return items;
    }
    text.remove_prefix(comma + 1);
  }
}

}  // namespace detail
}  // namespace common

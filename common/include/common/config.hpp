#pragma once

#include <charconv>
#include <filesystem>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace common {

class ConfigError : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

/// Flat key/value configuration.
///
/// Text format, one entry per line:
///
///     # Comment.
///     section.key: value
///     section.list: first, second, third
///
/// Keys are dotted paths. Supported value types: bool (`true` / `false`), integers, floating point,
/// std::string, and std::vector of those (comma-separated).
class Config {
 public:
  Config() = default;

  /// Throws ConfigError if the file cannot be read or is malformed.
  static Config fromFile(const std::filesystem::path& path);

  /// Throws ConfigError if `text` is malformed.
  static Config fromString(std::string_view text);

  bool contains(std::string_view key) const;

  /// Value at `key`. Throws ConfigError if the key is missing or its value is not a valid T.
  template <typename T>
  T get(std::string_view key) const;

  /// Value at `key`, or `fallback` if the key is missing.
  /// Throws ConfigError if the key is present but its value is not a valid T.
  template <typename T>
  T getOr(std::string_view key, const T& fallback) const;

  /// Entries whose key starts with `prefix.`, with that prefix removed.
  Config scoped(std::string_view prefix) const;

 private:
  const std::string* find(std::string_view key) const;

  template <typename T>
  static T convert(std::string_view key, std::string_view raw);

  std::map<std::string, std::string, std::less<>> entries_;
};

namespace detail {

std::string_view trim(std::string_view text);

/// Splits a comma-separated list and trims each item. An empty or blank text gives no items.
std::vector<std::string_view> splitList(std::string_view text);

template <typename T>
struct IsVector : std::false_type {};
template <typename T>
struct IsVector<std::vector<T>> : std::true_type {};

template <typename T>
std::optional<T> parseValue(std::string_view text) {
  if constexpr (std::is_same_v<T, bool>) {
    if (text == "true") return true;
    if (text == "false") return false;
    return std::nullopt;
  } else if constexpr (std::is_arithmetic_v<T>) {
    T value{};
    const char* end = text.data() + text.size();
    const auto [parsed_end, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc{} || parsed_end != end) return std::nullopt;
    return value;
  } else if constexpr (std::is_same_v<T, std::string>) {
    return std::string(text);
  } else if constexpr (IsVector<T>::value) {
    T values;
    for (const std::string_view item : splitList(text)) {
      auto value = parseValue<typename T::value_type>(item);
      if (!value) return std::nullopt;
      values.push_back(std::move(*value));
    }
    return values;
  } else {
    static_assert(!sizeof(T), "Unsupported config value type");
  }
}

}  // namespace detail

template <typename T>
T Config::convert(std::string_view key, std::string_view raw) {
  std::optional<T> value = detail::parseValue<T>(raw);
  if (!value) {
    throw ConfigError("Config: invalid value '" + std::string(raw) + "' for key '" +
                      std::string(key) + "'");
  }
  return std::move(*value);
}

template <typename T>
T Config::get(std::string_view key) const {
  const std::string* raw = find(key);
  if (raw == nullptr) {
    throw ConfigError("Config: missing key '" + std::string(key) + "'");
  }
  return convert<T>(key, *raw);
}

template <typename T>
T Config::getOr(std::string_view key, const T& fallback) const {
  const std::string* raw = find(key);
  return raw == nullptr ? fallback : convert<T>(key, *raw);
}

}  // namespace common

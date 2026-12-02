#pragma once

#include <functional>
#include <sstream>
#include <string_view>

/// Logging. Each call writes one line, made of its arguments streamed one after the other:
///
///     common::log::warn("Dropped ", count, " packets from ", sensor);
namespace common::log {

enum class Level { kDebug, kInfo, kWarning, kError };

std::string_view toString(Level level);

using Sink = std::function<void(Level level, std::string_view message)>;

/// Replaces the process-wide sink and returns the previous one. The default sink writes to stderr.
/// Thread-safe.
Sink setSink(Sink sink);

/// Sends one line to the current sink. Thread-safe.
void write(Level level, std::string_view message);

namespace detail {

template <typename... Args>
void write(Level level, const Args&... args) {
  std::ostringstream message;
  (message << ... << args);
  log::write(level, message.view());
}

}  // namespace detail

template <typename... Args>
void debug(const Args&... args) {
  detail::write(Level::kDebug, args...);
}

template <typename... Args>
void info(const Args&... args) {
  detail::write(Level::kInfo, args...);
}

template <typename... Args>
void warn(const Args&... args) {
  detail::write(Level::kWarning, args...);
}

template <typename... Args>
void error(const Args&... args) {
  detail::write(Level::kError, args...);
}

}  // namespace common::log

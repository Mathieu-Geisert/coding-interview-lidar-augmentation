#pragma once

#include <functional>
#include <sstream>
#include <string_view>

namespace common {

enum class LogLevel { kDebug, kInfo, kWarning, kError };

std::string_view toString(LogLevel level);

using LogSink = std::function<void(LogLevel level, std::string_view message)>;

/// Replaces the process-wide log sink and returns the previous one.
/// The default sink writes to stderr. Thread-safe.
LogSink setLogSink(LogSink sink);

/// Sends `message` to the current sink. Thread-safe.
void log(LogLevel level, std::string_view message);

namespace detail {

/// Accumulates one streamed log line and emits it on destruction.
class LogLine {
 public:
  explicit LogLine(LogLevel level) : level_(level) {}
  LogLine(const LogLine&) = delete;
  LogLine& operator=(const LogLine&) = delete;
  ~LogLine() { log(level_, stream_.view()); }

  template <typename T>
  LogLine& operator<<(const T& value) {
    stream_ << value;
    return *this;
  }

 private:
  LogLevel level_;
  std::ostringstream stream_;
};

}  // namespace detail
}  // namespace common

/// Streams one log line: `LOG(kWarning) << "Dropped " << count << " packets";`
#define LOG(level) ::common::detail::LogLine(::common::LogLevel::level)

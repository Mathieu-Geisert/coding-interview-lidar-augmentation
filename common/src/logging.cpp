#include "common/logging.hpp"

#include <iostream>
#include <mutex>
#include <utility>

namespace common {
namespace {

void writeToStderr(LogLevel level, std::string_view message) {
  std::cerr << '[' << toString(level) << "] " << message << '\n';
}

std::mutex& sinkMutex() {
  static std::mutex mutex;
  return mutex;
}

LogSink& currentSink() {
  static LogSink sink = writeToStderr;
  return sink;
}

}  // namespace

std::string_view toString(LogLevel level) {
  switch (level) {
    case LogLevel::kDebug:
      return "DEBUG";
    case LogLevel::kInfo:
      return "INFO";
    case LogLevel::kWarning:
      return "WARNING";
    case LogLevel::kError:
      return "ERROR";
  }
  return "UNKNOWN";
}

LogSink setLogSink(LogSink sink) {
  std::lock_guard lock(sinkMutex());
  return std::exchange(currentSink(), sink ? std::move(sink) : LogSink(writeToStderr));
}

void log(LogLevel level, std::string_view message) {
  std::lock_guard lock(sinkMutex());
  currentSink()(level, message);
}

}  // namespace common

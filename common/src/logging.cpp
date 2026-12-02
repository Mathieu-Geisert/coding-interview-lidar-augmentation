#include "common/logging.hpp"

#include <iostream>
#include <mutex>
#include <utility>

namespace common::log {
namespace {

void writeToStderr(Level level, std::string_view message) {
  std::cerr << '[' << toString(level) << "] " << message << '\n';
}

std::mutex& sinkMutex() {
  static std::mutex mutex;
  return mutex;
}

Sink& currentSink() {
  static Sink sink = writeToStderr;
  return sink;
}

}  // namespace

std::string_view toString(Level level) {
  switch (level) {
    case Level::kDebug:
      return "DEBUG";
    case Level::kInfo:
      return "INFO";
    case Level::kWarning:
      return "WARNING";
    case Level::kError:
      return "ERROR";
  }
  return "UNKNOWN";
}

Sink setSink(Sink sink) {
  std::lock_guard lock(sinkMutex());
  return std::exchange(currentSink(), sink ? std::move(sink) : Sink(writeToStderr));
}

void write(Level level, std::string_view message) {
  std::lock_guard lock(sinkMutex());
  currentSink()(level, message);
}

}  // namespace common::log

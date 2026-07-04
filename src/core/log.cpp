#include "core/log.h"

#include <cstdio>
#include <mutex>

// Minimal standalone logger: the full noctalia shell writes to a rotating log
// file (initLogFile) and a settings-driven level; this CLI only ever needs
// stderr, gated by a simple runtime level, so those hooks are no-ops here.

namespace {

  std::mutex g_levelMutex;
  LogLevel g_level = LogLevel::Info;

  const char* levelLabel(LogLevel level) {
    switch (level) {
    case LogLevel::Debug:
      return "debug";
    case LogLevel::Info:
      return "info";
    case LogLevel::Warn:
      return "warn";
    case LogLevel::Error:
      return "error";
    }
    return "?";
  }

} // namespace

void setLogLevel(LogLevel level) {
  std::scoped_lock lock(g_levelMutex);
  g_level = level;
}

void initLogFile() {
  // No log file in the standalone CLI — everything goes to stderr.
}

namespace detail {

  void logMessage(LogLevel level, const char* section, std::string_view msg) {
    {
      std::scoped_lock lock(g_levelMutex);
      if (level < g_level) {
        return;
      }
    }
    if (section != nullptr) {
      std::fprintf(stderr, "[%s] %s: %.*s\n", levelLabel(level), section, static_cast<int>(msg.size()), msg.data());
    } else {
      std::fprintf(stderr, "[%s] %.*s\n", levelLabel(level), static_cast<int>(msg.size()), msg.data());
    }
  }

} // namespace detail

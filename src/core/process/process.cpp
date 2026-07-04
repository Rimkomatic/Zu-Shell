#include "core/process/process.h"

#include <array>
#include <cstdio>
#include <sys/wait.h>

// This standalone CLI only ever calls process::runSync(const std::string&)
// (used by the template engine for pre/post hooks and *_dynamic paths). The
// rest of process.h's surface belongs to the interactive shell (async runs
// with callbacks, systemd units, detached launches, ...) and is left
// undefined here on purpose — nothing in the CLI's link closure references
// it, so it costs nothing until a real use appears.

namespace process {

  RunResult runSync(const std::string& command) {
    RunResult result;
    if (command.empty()) {
      return result;
    }

    std::FILE* pipe = ::popen(command.c_str(), "r");
    if (pipe == nullptr) {
      result.err = "popen failed";
      return result;
    }

    std::array<char, 4096> buffer{};
    std::size_t n = 0;
    while ((n = std::fread(buffer.data(), 1, buffer.size(), pipe)) > 0) {
      result.out.append(buffer.data(), n);
    }

    const int status = ::pclose(pipe);
    if (status < 0) {
      result.exitCode = -1;
    } else if (WIFEXITED(status)) {
      result.exitCode = WEXITSTATUS(status);
    } else {
      result.exitCode = -1;
    }
    return result;
  }

} // namespace process

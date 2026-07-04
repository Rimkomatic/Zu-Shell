#pragma once

namespace noctalia::theme {

  // Entry point for the standalone `custom-theme` executable:
  //
  //   custom-theme <wallpaper> [options]
  //   custom-theme --palette <name> [options]
  //
  // Returns a process exit code. Does not touch Application / event loop /
  // config — pure function of (argv, stdout, stderr).
  int runCli(int argc, char* argv[]);

} // namespace noctalia::theme

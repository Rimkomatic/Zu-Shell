#include "core/files/resource_paths.h"

#include <array>
#include <cstdlib>
#include <system_error>
#include <vector>

#if defined(__linux__)
#include <climits>
#include <unistd.h>
#endif

// Standalone resolution for where `templates/builtin.toml` (and friends)
// live. The full noctalia shell resolves this against its own install
// layout; this CLI ships its own runtime data (templates/, cache/,
// generated/ at the project root — see CONTRIBUTING.md upstream for the
// shell's own lookup order) so it has to find its own root:
//
//   1. $CUSTOM_THEME_ASSETS_DIR       — explicit override, always wins
//   2. next to the running binary     — covers `meson setup build && ninja`
//                                       (binary in build/, templates/ one
//                                       level up) and portable/relocatable
//                                       installs
//   3. $XDG_DATA_HOME/custom-theme, ~/.local/share/custom-theme
//   4. /usr/local/share/custom-theme, /usr/share/custom-theme
//   5. the current working directory — lets `./custom-theme` work when run
//      straight from the project root
//
// Each candidate is accepted once it contains a `templates` directory. If
// nothing matches, we fall back to the exe-relative guess so a subsequent
// "failed to open .../templates/builtin.toml" error points somewhere
// sensible instead of somewhere empty.

namespace paths {

  namespace {

    std::filesystem::path currentExecutablePath() {
#if defined(__linux__)
      std::array<char, PATH_MAX> buffer{};
      const ssize_t n = ::readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
      if (n > 0) {
        return std::filesystem::path(std::string(buffer.data(), static_cast<std::size_t>(n)));
      }
#endif
      return {};
    }

    bool hasTemplatesDir(const std::filesystem::path& candidate) {
      std::error_code ec;
      return std::filesystem::is_directory(candidate / "templates", ec);
    }

    std::filesystem::path normalize(const std::filesystem::path& candidate) {
      std::error_code ec;
      auto canonical = std::filesystem::weakly_canonical(candidate, ec);
      return ec ? candidate : canonical;
    }

    std::filesystem::path computeAssetsRoot() {
      if (const char* env = std::getenv("CUSTOM_THEME_ASSETS_DIR"); env != nullptr && env[0] != '\0') {
        return normalize(env);
      }

      std::vector<std::filesystem::path> candidates;

      if (const auto exe = currentExecutablePath(); !exe.empty()) {
        const auto exeDir = exe.parent_path();
        candidates.push_back(exeDir / "..");    // meson `build/` -> project root
        candidates.push_back(exeDir);           // assets shipped next to the binary
        candidates.push_back(exeDir / ".." / "share" / "custom-theme"); // <prefix>/bin + <prefix>/share
      }

      if (const char* xdgData = std::getenv("XDG_DATA_HOME"); xdgData != nullptr && xdgData[0] != '\0') {
        candidates.push_back(std::filesystem::path(xdgData) / "custom-theme");
      } else if (const char* home = std::getenv("HOME"); home != nullptr && home[0] != '\0') {
        candidates.emplace_back(std::filesystem::path(home) / ".local" / "share" / "custom-theme");
      }

      candidates.emplace_back("/usr/local/share/custom-theme");
      candidates.emplace_back("/usr/share/custom-theme");

      std::error_code ec;
      candidates.push_back(std::filesystem::current_path(ec));

      for (const auto& candidate : candidates) {
        if (candidate.empty()) {
          continue;
        }
        auto resolved = normalize(candidate);
        if (hasTemplatesDir(resolved)) {
          return resolved;
        }
      }

      // Nothing matched — best-effort fallback so error messages point
      // somewhere plausible instead of nowhere.
      if (const auto exe = currentExecutablePath(); !exe.empty()) {
        return normalize(exe.parent_path() / "..");
      }
      return std::filesystem::current_path(ec);
    }

  } // namespace

  const std::filesystem::path& assetsRoot() {
    static const std::filesystem::path root = computeAssetsRoot();
    return root;
  }

  std::filesystem::path assetPath(std::string_view relativePath) { return assetsRoot() / relativePath; }

} // namespace paths

#include "theme/cli.h"

#include "core/files/resource_paths.h"
#include "core/log.h"
#include "theme/builtin_palettes.h"
#include "theme/builtin_templates.h"
#include "theme/image_loader.h"
#include "theme/json_output.h"
#include "theme/palette_generator.h"
#include "theme/scheme.h"
#include "theme/template_engine.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace noctalia::theme {

  namespace {

    constexpr const char* kHelpText =
        "Usage:\n"
        "  custom-theme <wallpaper> [options]\n"
        "  custom-theme --palette <name> [options]\n"
        "\n"
        "Extracts a color scheme from a wallpaper (or loads a built-in named\n"
        "palette) and renders the enabled templates from the builtin template\n"
        "catalog (templates/builtin.toml) with it.\n"
        "\n"
        "Options:\n"
        "  --scheme <name>      Palette generation scheme (default: m3-content).\n"
        "                       m3-tonal-spot, m3-content, m3-fruit-salad, m3-rainbow,\n"
        "                       m3-monochrome, vibrant, faithful, soft, dysfunctional, muted\n"
        "  --palette <name>     Use a built-in named palette instead of an image.\n"
        "                       See --list-palettes. Mutually exclusive with <wallpaper>.\n"
        "  --mode <dark|light>  Which mode templates see as \"default\" (default: dark).\n"
        "  --templates <ids>    Comma-separated builtin template ids to apply.\n"
        "                       Default: all. See --list-templates.\n"
        "  --no-apply           Generate the palette but don't render any templates.\n"
        "  --json <path|->      Also write the generated palette as JSON (\"-\" = stdout).\n"
        "  --assets-dir <dir>   Override where templates/builtin.toml is looked up.\n"
        "  --verbose            Show debug-level log output.\n"
        "  --list-templates     Print the built-in template catalog and exit.\n"
        "  --list-palettes      Print the built-in named palettes and exit.\n"
        "  -h, --help           Show this help.\n";

    struct Options {
      std::string wallpaper;
      std::string paletteName;
      Scheme scheme = Scheme::Content;
      std::string mode = "dark";
      std::unordered_set<std::string> templateIds;
      bool noApply = false;
      bool wantJson = false;
      std::string jsonPath;
      std::string assetsDir;
      bool verbose = false;
      bool listTemplates = false;
      bool listPalettes = false;
    };

    std::vector<std::string> splitCsv(std::string_view s) {
      std::vector<std::string> out;
      std::size_t start = 0;
      while (start <= s.size()) {
        const std::size_t comma = s.find(',', start);
        const std::string_view piece = comma == std::string_view::npos ? s.substr(start) : s.substr(start, comma - start);
        if (!piece.empty()) {
          out.emplace_back(piece);
        }
        if (comma == std::string_view::npos) {
          break;
        }
        start = comma + 1;
      }
      return out;
    }

    // Populates `out`. Returns an exit code if execution should stop right
    // away (--help or a parse error); nullopt means "keep going".
    std::optional<int> parseArgs(int argc, char* argv[], Options& out) {
      for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];

        auto needValue = [&](std::string_view flag) -> std::optional<std::string_view> {
          if (i + 1 >= argc) {
            std::println(stderr, "error: {} requires a value", flag);
            return std::nullopt;
          }
          return std::string_view(argv[++i]);
        };

        if (arg == "-h" || arg == "--help") {
          std::println("{}", kHelpText);
          return 0;
        }
        if (arg == "--list-templates") {
          out.listTemplates = true;
          continue;
        }
        if (arg == "--list-palettes") {
          out.listPalettes = true;
          continue;
        }
        if (arg == "--no-apply") {
          out.noApply = true;
          continue;
        }
        if (arg == "--verbose") {
          out.verbose = true;
          continue;
        }
        if (arg == "--scheme") {
          const auto v = needValue(arg);
          if (!v) {
            return 1;
          }
          const auto parsed = schemeFromString(*v);
          if (!parsed) {
            std::println(stderr, "error: unknown --scheme '{}'", *v);
            return 1;
          }
          out.scheme = *parsed;
          continue;
        }
        if (arg == "--palette") {
          const auto v = needValue(arg);
          if (!v) {
            return 1;
          }
          out.paletteName = *v;
          continue;
        }
        if (arg == "--mode") {
          const auto v = needValue(arg);
          if (!v) {
            return 1;
          }
          if (*v != "dark" && *v != "light") {
            std::println(stderr, "error: --mode must be 'dark' or 'light', got '{}'", *v);
            return 1;
          }
          out.mode = *v;
          continue;
        }
        if (arg == "--templates") {
          const auto v = needValue(arg);
          if (!v) {
            return 1;
          }
          for (auto& id : splitCsv(*v)) {
            out.templateIds.insert(std::move(id));
          }
          continue;
        }
        if (arg == "--json") {
          const auto v = needValue(arg);
          if (!v) {
            return 1;
          }
          out.jsonPath = *v;
          out.wantJson = true;
          continue;
        }
        if (arg == "--assets-dir") {
          const auto v = needValue(arg);
          if (!v) {
            return 1;
          }
          out.assetsDir = *v;
          continue;
        }
        if (arg.starts_with("-") && arg != "-") {
          std::println(stderr, "error: unknown option '{}'", arg);
          std::println(stderr, "Run 'custom-theme --help' for usage.");
          return 1;
        }
        if (!out.wallpaper.empty()) {
          std::println(stderr, "error: unexpected extra argument '{}'", arg);
          return 1;
        }
        out.wallpaper = std::string(arg);
      }
      return std::nullopt;
    }

    std::string joinOutputPaths(const std::vector<std::string>& outputs) {
      std::string joined;
      for (std::size_t i = 0; i < outputs.size(); ++i) {
        if (i > 0) {
          joined += ", ";
        }
        joined += outputs[i];
      }
      return joined;
    }

    int runListTemplates() {
      std::string err;
      const auto templates = loadBuiltinTemplateInfo(&err);
      if (templates.empty() && !err.empty()) {
        std::println(stderr, "error: failed to read the builtin template catalog: {}", err);
        std::println(stderr, "  looked in: {}", paths::assetPath("templates/builtin.toml").string());
        return 1;
      }
      if (templates.empty()) {
        std::println("(no builtin templates found in {})", paths::assetPath("templates/builtin.toml").string());
        return 0;
      }
      std::string currentCategory;
      for (const auto& t : templates) {
        if (t.category != currentCategory) {
          currentCategory = t.category;
          std::println("\n{}:", currentCategory.empty() ? "(uncategorized)" : currentCategory);
        }
        const std::string outputs = t.outputDynamic ? "(output resolved at apply time)" : joinOutputPaths(t.outputPaths);
        std::println("  {:<18} {:<32} -> {}", t.id, t.name.empty() ? t.id : t.name, outputs);
      }
      return 0;
    }

    int runListPalettes() {
      std::println("Built-in named palettes (use with --palette \"Name\"):\n");
      for (const auto& p : builtinPalettes()) {
        std::println("  {}", p.name);
      }
      return 0;
    }

  } // namespace

  int runCli(int argc, char* argv[]) {
    Options options;
    if (const auto earlyExit = parseArgs(argc, argv, options)) {
      return *earlyExit;
    }

    setLogLevel(options.verbose ? LogLevel::Debug : LogLevel::Info);

    // Must happen before the first paths::assetPath() call anywhere below --
    // assetsRoot() resolves and caches itself on first use.
    if (!options.assetsDir.empty()) {
      ::setenv("CUSTOM_THEME_ASSETS_DIR", options.assetsDir.c_str(), 1);
    }

    if (options.listTemplates) {
      return runListTemplates();
    }
    if (options.listPalettes) {
      return runListPalettes();
    }

    if (options.wallpaper.empty() == options.paletteName.empty()) {
      std::println(stderr, "error: give exactly one of <wallpaper> or --palette <name>");
      std::println(stderr, "Run 'custom-theme --help' for usage.");
      return 1;
    }

    GeneratedPalette palette;

    if (!options.paletteName.empty()) {
      const BuiltinPalette* found = findBuiltinPalette(options.paletteName);
      if (found == nullptr) {
        std::println(stderr, "error: unknown palette '{}'", options.paletteName);
        std::println(stderr, "Run 'custom-theme --list-palettes' to see available names.");
        return 1;
      }
      palette = expandBuiltinPalette(*found);
      std::println("Loaded palette '{}'.", options.paletteName);
    } else {
      if (!std::filesystem::exists(options.wallpaper)) {
        std::println(stderr, "error: wallpaper not found: {}", options.wallpaper);
        return 1;
      }

      std::println("Loading {}...", options.wallpaper);
      const auto loaded = loadAndResize(options.wallpaper, options.scheme);
      if (!loaded) {
        std::println(stderr, "error: failed to load wallpaper: {}", loaded.error());
        return 2;
      }

      std::println("Generating palette ({})...", schemeToString(options.scheme));
      auto generated = generate(loaded->rgb, options.scheme);
      if (!generated) {
        std::println(stderr, "error: failed to generate palette: {}", generated.error());
        return 2;
      }
      palette = std::move(*generated);
    }

    if (options.wantJson) {
      const std::string json = toJson(palette, options.scheme, Variant::Both);
      if (options.jsonPath == "-") {
        std::println("{}", json);
      } else {
        std::ofstream out(options.jsonPath);
        if (!out) {
          std::println(stderr, "error: failed to write JSON to {}", options.jsonPath);
          return 2;
        }
        out << json;
        std::println("Wrote palette JSON to {}", options.jsonPath);
      }
    }

    if (options.noApply) {
      return 0;
    }

    if (!options.templateIds.empty()) {
      std::unordered_set<std::string> known;
      for (const auto& t : availableTemplates()) {
        known.insert(t.id);
      }
      for (const auto& id : options.templateIds) {
        if (!known.contains(id)) {
          std::println(stderr, "warning: unknown template id '{}' (see --list-templates)", id);
        }
      }
    }

    TemplateEngine::Options engineOptions;
    engineOptions.defaultMode = options.mode;
    engineOptions.imagePath = options.wallpaper;
    engineOptions.schemeType = std::string(schemeToString(options.scheme));
    if (engineOptions.schemeType.starts_with("m3-")) {
      engineOptions.schemeType = engineOptions.schemeType.substr(3);
    }
    engineOptions.enabledTemplates = options.templateIds;
    engineOptions.verbose = true;

    TemplateEngine engine(TemplateEngine::makeThemeData(palette), engineOptions);
    const std::filesystem::path catalog = paths::assetPath("templates/builtin.toml");

    if (!std::filesystem::exists(catalog)) {
      std::println(stderr, "error: builtin template catalog not found: {}", catalog.string());
      std::println(
          stderr, "  set --assets-dir (or $CUSTOM_THEME_ASSETS_DIR) to the directory containing templates/builtin.toml"
      );
      return 2;
    }

    std::println("Applying templates from {}...", catalog.string());
    bool applied = false;
    try {
      applied = engine.processConfigFile(catalog);
    } catch (const std::exception& e) {
      std::println(stderr, "error: failed to process {}: {}", catalog.string(), e.what());
      return 3;
    }
    if (!applied) {
      std::println(stderr, "error: one or more templates failed to render (see warnings above).");
      return 3;
    }

    std::println("Done.");
    return 0;
  }

} // namespace noctalia::theme

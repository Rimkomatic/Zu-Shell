cat > README.md << 'EOF'
# custom-theme

A standalone CLI that extracts a color palette from a wallpaper — or loads a
built-in named palette — and renders it into your app configs (GTK, kitty,
Hyprland, ...) through a small matugen-style templating engine.

Built on Google's material-color-utilities for the Material You (M3)
schemes, plus five custom HSL-based schemes for a less "Material You" look.
No desktop shell, no daemon, no config service — run it and it writes files.

## Requirements

- A C++23 compiler — GCC 14 or newer (the CLI uses std::println)
- Meson + Ninja
- nlohmann-json and tomlplusplus development headers
- curl (only if you need to re-fetch third_party/stb/stb_image.h)

Arch:
    sudo pacman -S meson ninja gcc nlohmann-json tomlplusplus

Debian/Ubuntu:
    sudo apt install meson ninja-build g++-14 nlohmann-json3-dev
    # tomlplusplus isn't in every release; if `meson setup` errors on it,
    # vendor the single header from github.com/marzer/tomlplusplus instead.

Fedora:
    sudo dnf install meson ninja-build gcc-c++ json-devel tomlplusplus-devel

## Getting the code

    git clone <your-repo-url> custom-theme
    cd custom-theme

third_party/stb/stb_image.h is committed directly in this repo (single
public-domain header), so nothing else needs fetching. If it's ever missing:

    curl -L -o third_party/stb/stb_image.h \
      https://raw.githubusercontent.com/nothings/stb/master/stb_image.h

## Building

    meson setup build
    ninja -C build

Re-run `meson setup build` whenever meson.build itself changes; `ninja -C
build` is enough for source changes.

## Usage

    ./build/custom-theme --help
    ./build/custom-theme --list-templates
    ./build/custom-theme --list-palettes

    # Generate a palette from a wallpaper and apply every enabled template
    ./build/custom-theme ~/Pictures/wallpaper.jpg

    # Pick a generation scheme and a mode
    ./build/custom-theme ~/Pictures/wallpaper.jpg --scheme vibrant --mode light

    # Only touch specific templates
    ./build/custom-theme ~/Pictures/wallpaper.jpg --templates kitty,gtk

    # Inspect the palette without writing any template output
    ./build/custom-theme ~/Pictures/wallpaper.jpg --no-apply --json -

    # Use a built-in named palette instead of extracting from an image
    ./build/custom-theme --palette "Catppuccin"

Schemes: m3-tonal-spot, m3-content, m3-fruit-salad, m3-rainbow,
m3-monochrome (Material You / HCT-based) and vibrant, faithful, soft,
dysfunctional, muted (custom HSL-based, not Material You).

## Adding your own app templates

Every template needs two things:

1. A file in templates/ using {{colors.TOKEN.default.hex}} placeholders
   (loop with `<* for key, value in colors *> ... <* endfor *>` for every
   token; see templates/*.mustache for real examples)
2. A matching pair in templates/builtin.toml:

    [catalog.myapp]
    name = "My App"
    category = "Whatever"

    [templates.myapp]
    input_path = "myapp.mustache"
    output_path = "$XDG_CONFIG_HOME/myapp/theme.conf"
    post_hook = "myapp --reload"   # optional: nudge the app to pick it up

output_path also accepts an array (["path1", "path2"]) if one template needs
to land in more than one place (GTK 3 + GTK 4, for example).

## Wiring it into a wallpaper setter

custom-theme doesn't set your wallpaper itself — pair it with whatever you
already use. Two ready-to-use scripts are in scripts/:

- scripts/set-wallpaper.sh <image> — sets the wallpaper (via swww by
  default; swap that line for hyprpaper/swaybg/feh/whatever) and rethemes
  from the same image in one step. Extra args after -- are forwarded to
  custom-theme.
- scripts/random-wallpaper.sh [dir] — picks a random image from a directory
  (default ~/Pictures/Wallpapers) and does the same. Bind it to a keyboard
  shortcut or a systemd timer for a rotating, auto-themed desktop.

    ./scripts/set-wallpaper.sh ~/Pictures/wallpaper.jpg -- --scheme vibrant
    ./scripts/random-wallpaper.sh ~/Pictures/Wallpapers

## Project layout

    src/theme/           the actual pipeline: image loading, palette
                          generation, the template engine, builtin catalog
    src/core/, src/util/ standalone support (logging, process spawning,
                          asset path resolution, file/string helpers)
    third_party/          vendored material-color-utilities + stb_image
    templates/            builtin.toml catalog + the .mustache templates
    scripts/              wallpaper-setter integration helpers

## License

third_party/material_color_utilities/ is Apache-2.0 (Google) — its LICENSE
file is included. third_party/stb/stb_image.h is public domain/MIT, per its
own header. Everything else here is derived from noctalia-shell's theming
engine (MIT) — check that project's license before redistributing this repo
publicly, and keep attribution if you do.
EOF



# custom-theme — command reference

Complete reference for every flag `custom-theme` accepts, plus the
`templates/builtin.toml` fields and wrapper scripts that go with it.

## Synopsis

```
custom-theme <wallpaper> [options]
custom-theme --palette <name> [options]
custom-theme --list-templates
custom-theme --list-palettes
custom-theme --help
```

Exactly one of `<wallpaper>` or `--palette <name>` is required for a normal
run. `--list-templates`, `--list-palettes`, and `--help`/`-h` are standalone
and ignore everything else on the command line.

---

## Options

### `<wallpaper>` (positional)

Path to an image file to extract a palette from. Any format `stb_image`
supports (PNG, JPEG, BMP, GIF, TGA, PSD, HDR, PIC, PNM). Mutually exclusive
with `--palette`.

```sh
custom-theme ~/Pictures/wallpaper.jpg
```

### `--palette <name>`

Use a built-in named palette instead of extracting one from an image.
Mutually exclusive with `<wallpaper>`. Name must match exactly (case- and
spelling-sensitive) — see `--list-palettes`.

```sh
custom-theme --palette "Catppuccin"
```

### `--scheme <name>`

Which palette-generation algorithm to use. Only meaningful with a
`<wallpaper>` — ignored (and unnecessary) with `--palette`, since named
palettes are already fully defined.

**Default:** `m3-content`

| Value            | Family              | Notes                                                             |
|------------------|----------------------|--------------------------------------------------------------------|
| `m3-tonal-spot`  | Material You (HCT)  | The "default" Material You look — calm, moderate chroma            |
| `m3-content`     | Material You (HCT)  | Stays closest to the actual seed color                              |
| `m3-fruit-salad` | Material You (HCT)  | More colorful; secondary/tertiary pushed to distinct, saturated hues|
| `m3-rainbow`     | Material You (HCT)  | Near-desaturated surfaces, one vivid accent                         |
| `m3-monochrome`  | Material You (HCT)  | Chroma pushed toward zero almost everywhere — near-grayscale        |
| `vibrant`        | Custom (HSL)        | Chases the most saturated colors actually present in the image      |
| `faithful`       | Custom (HSL)        | Closest to "what colors does this photo really have"                |
| `soft`           | Custom (HSL)        | Same picking as `faithful`, gentler contrast/saturation on output   |
| `dysfunctional`  | Custom (HSL)        | Deliberately picks the 2nd-most-dominant, hue-*distant* color family|
| `muted`          | Custom (HSL)        | Pure pixel-count ranking, no chroma filtering — naturally desaturated|

```sh
custom-theme wall.jpg --scheme vibrant
```

### `--mode <dark|light>`

Which variant of the generated palette templates see when they ask for the
"default" color (`{{colors.primary.default.hex}}`). Both `dark` and `light`
variants are always generated and available explicitly
(`{{colors.primary.dark.hex}}` / `{{colors.primary.light.hex}}`) regardless
of this flag — it only controls what `.default.` (and the bare `{{mode}}`
variable) resolve to.

**Default:** `dark`

```sh
custom-theme wall.jpg --mode light
```

### `--templates <ids>`

Comma-separated list of template ids (from `templates/builtin.toml`) to
render. Unknown ids print a warning but don't fail the run — everything
else still gets applied.

**Default:** every enabled template in the catalog.

```sh
custom-theme wall.jpg --templates kitty
custom-theme wall.jpg --templates kitty,css-variables
```

### `--no-apply`

Generate the palette but skip rendering any templates. Useful with `--json`
to just inspect what would be generated.

```sh
custom-theme wall.jpg --no-apply --json -
```

### `--json <path|->`

Also write the generated palette as JSON (`{"dark": {...}, "light": {...}}`,
every token as `#rrggbb`). Use `-` for stdout, or a real path to save it.

```sh
custom-theme wall.jpg --json -                  # print to stdout
custom-theme wall.jpg --json ~/palette.json     # save to a file
```

### `--assets-dir <dir>`

Override where `templates/builtin.toml` is looked up, for this run only.
Equivalent to setting `$CUSTOM_THEME_ASSETS_DIR` (the flag takes priority
if both are set). Useful when running the binary from somewhere other than
its normal build/install location.

```sh
custom-theme wall.jpg --assets-dir /path/to/custom-theme
```

### `--verbose`

Raise the log level to `debug`. All logging goes to stderr regardless, so
this doesn't affect `--json -` output on stdout.

```sh
custom-theme wall.jpg --verbose
```

### `--list-templates`

Print every template in the catalog, grouped by category, with its id,
display name, and resolved output path(s), then exit. Doesn't need a
wallpaper or `--palette`.

```sh
custom-theme --list-templates
```

### `--list-palettes`

Print every built-in named palette (for use with `--palette`), then exit.

```sh
custom-theme --list-palettes
```

### `-h`, `--help`

Print usage and exit.

---

## Exit codes

| Code | Meaning                                                              |
|------|-----------------------------------------------------------------------|
| `0`  | Success                                                                |
| `1`  | Bad arguments / usage error (unknown flag, missing value, conflicting `<wallpaper>`/`--palette`, unknown `--scheme`, bad `--mode`) |
| `2`  | Wallpaper/palette resolved but couldn't load the image, generate a palette, write `--json`, or find `templates/builtin.toml` |
| `3`  | Palette generated fine, but one or more templates failed to render    |

## Environment variables

| Variable                   | Effect                                                              |
|-----------------------------|-----------------------------------------------------------------------|
| `CUSTOM_THEME_ASSETS_DIR`   | Same as `--assets-dir` — where to look for `templates/builtin.toml`  |
| `XDG_CONFIG_HOME`, `XDG_CACHE_HOME`, `XDG_DATA_HOME`, `XDG_STATE_HOME` | Used to expand `output_path` values in `templates/builtin.toml` (fall back to their spec defaults under `$HOME` if unset) |

---

## Common recipes

```sh
# Just look at what a wallpaper would produce, no files touched
custom-theme wall.jpg --no-apply --json -

# Full run: vibrant scheme, light mode, only kitty + gtk, keep a JSON copy
custom-theme wall.jpg --scheme vibrant --mode light --templates kitty,gtk --json ~/last-palette.json

# Compare every scheme on the same image
for s in m3-tonal-spot m3-content m3-fruit-salad m3-rainbow m3-monochrome \
         vibrant faithful soft dysfunctional muted; do
  echo "=== $s ==="
  custom-theme wall.jpg --scheme "$s" --no-apply --json - | grep -E '"primary"|"source_color"'
done

# Named palette, only the shell-env template
custom-theme --palette "Nord" --templates shell-env
```

---

## `templates/builtin.toml` fields

Not CLI flags, but this is the other half of "what you can do" — each
`[templates.<id>]` entry supports:

| Field                  | Type            | Meaning                                                        |
|-------------------------|-----------------|------------------------------------------------------------------|
| `input_path`            | string          | Template file, resolved relative to `builtin.toml`'s own folder |
| `input_path_modes`      | table `{dark=, light=}` | Pick a different input file per mode instead of one `input_path` |
| `output_path`           | string or array | Where to write the result. Supports `~`, `$XDG_*` tokens. Array = write the same output to multiple paths |
| `output_path_dynamic`   | string          | Shell command (templated) whose stdout lines become output paths, computed at apply time |
| `pre_hook` / `post_hook`| string          | Shell command (templated) run before/after writing this template's output(s) |
| `compare_to` / `colors_to_compare` | string / array | Render an expression and match it against a list of named colors, exposed as `{{closest_color}}` |
| `requires_path`         | string          | Skip this template entirely unless the given path exists (e.g. gate on whether an app is installed) |
| `index`                 | integer         | Explicit ordering when it matters (hooks running in sequence, etc.) |

Each `[templates.<id>]` should have a matching `[catalog.<id>]` with `name`
and `category` — purely cosmetic, used by `--list-templates`.

---

## Wrapper scripts (`scripts/`)

Not part of `custom-theme` itself, but ship alongside it in this repo:

```sh
scripts/set-wallpaper.sh <image> [-- extra custom-theme args]
scripts/random-wallpaper.sh [wallpaper-dir]     # default: ~/Pictures/Wallpapers
```

Both set the wallpaper (via `swww` by default) and retheme from the same
image in one step. See the main `README.md` for details.

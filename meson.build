project(
    'custom-theme',
    'cpp',
    default_options : ['cpp_std=c++23']
)

cpp = meson.get_compiler('cpp')
json_dep = dependency('nlohmann_json')

src = files(
    'src/main.cpp',

    'src/theme/cli.cpp',
    'src/theme/color.cpp',
    'src/theme/contrast.cpp',
    'src/theme/image_loader.cpp',
    'src/theme/palette_generator.cpp',
    'src/theme/json_output.cpp',
    'src/theme/scheme.cpp',
    'src/theme/template_engine.cpp',

    'src/theme/m3_schemes.cpp',
    'src/theme/custom_schemes.cpp',
    'src/theme/fixed_palette.cpp',

    'src/theme/builtin_palettes.cpp',
    'src/theme/custom_palettes.cpp',
    # community_palettes.cpp / community_templates.cpp are intentionally left
    # out of the standalone build: they pull in net/http_client.h (libcurl),
    # util/checksum.h (MD5), and core/deferred_call.h (main-loop callback
    # queue) for live-downloading community content, which belongs to the
    # always-running shell rather than a one-shot CLI. The files are still on
    # disk if you want to wire that up later.

    'src/theme/builtin_templates.cpp',

    'src/core/log.cpp',
    'src/core/process/process.cpp',
    'src/core/files/resource_paths.cpp',
    'src/render/core/image_decoder.cc',
)

# material_color_utilities is vendored as source (like Wuffs would be), not
# as a system package, so its .cc files have to be compiled into the target
# same as any other translation unit — the previous meson.build only listed
# the header search path and never actually built these, which is why the
# project never linked even before the CLI itself was touched.
mcu_src = files(
    'third_party/material_color_utilities/cpp/blend/blend.cc',
    'third_party/material_color_utilities/cpp/cam/cam.cc',
    'third_party/material_color_utilities/cpp/cam/hct.cc',
    'third_party/material_color_utilities/cpp/cam/hct_solver.cc',
    'third_party/material_color_utilities/cpp/cam/viewing_conditions.cc',
    'third_party/material_color_utilities/cpp/contrast/contrast.cc',
    'third_party/material_color_utilities/cpp/dislike/dislike.cc',
    'third_party/material_color_utilities/cpp/dynamiccolor/dynamic_color.cc',
    'third_party/material_color_utilities/cpp/dynamiccolor/dynamic_scheme.cc',
    'third_party/material_color_utilities/cpp/dynamiccolor/material_dynamic_colors.cc',
    'third_party/material_color_utilities/cpp/palettes/tones.cc',
    'third_party/material_color_utilities/cpp/quantize/celebi.cc',
    'third_party/material_color_utilities/cpp/quantize/lab.cc',
    'third_party/material_color_utilities/cpp/quantize/wsmeans.cc',
    'third_party/material_color_utilities/cpp/quantize/wu.cc',
    'third_party/material_color_utilities/cpp/scheme/scheme_content.cc',
    'third_party/material_color_utilities/cpp/scheme/scheme_expressive.cc',
    'third_party/material_color_utilities/cpp/scheme/scheme_fidelity.cc',
    'third_party/material_color_utilities/cpp/scheme/scheme_fruit_salad.cc',
    'third_party/material_color_utilities/cpp/scheme/scheme_monochrome.cc',
    'third_party/material_color_utilities/cpp/scheme/scheme_neutral.cc',
    'third_party/material_color_utilities/cpp/scheme/scheme_rainbow.cc',
    'third_party/material_color_utilities/cpp/scheme/scheme_tonal_spot.cc',
    'third_party/material_color_utilities/cpp/scheme/scheme_vibrant.cc',
    'third_party/material_color_utilities/cpp/score/score.cc',
    'third_party/material_color_utilities/cpp/temperature/temperature_cache.cc',
    'third_party/material_color_utilities/cpp/utils/utils.cc',
)

inc = include_directories(
    'src',
    'third_party/material_color_utilities',
    'third_party/stb',
)

executable(
    'custom-theme',
    src,
    mcu_src,
    include_directories: inc,
    dependencies: [
        json_dep,
    ],
    install: true,
)

# `templates/builtin.toml` + the template files it points to, installed at
# <prefix>/share/custom-theme/templates so it lands exactly where
# resource_paths.cpp's `<exeDir>/../share/custom-theme` candidate looks; see
# src/core/files/resource_paths.cpp for the full search order (including
# $CUSTOM_THEME_ASSETS_DIR for dev/portable use).
install_subdir('templates', install_dir: 'share/custom-theme')

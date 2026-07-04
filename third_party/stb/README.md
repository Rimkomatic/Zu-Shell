# stb_image

`src/render/core/image_decoder.cc` decodes wallpapers via `stb_image.h`
(public domain / MIT, single header, https://github.com/nothings/stb).

It is not vendored in this tree yet. Fetch it once:

```sh
curl -L -o third_party/stb/stb_image.h \
  https://raw.githubusercontent.com/nothings/stb/master/stb_image.h
```

That's the only file needed — `image_decoder.cc` already has
`#define STB_IMAGE_IMPLEMENTATION` so no separate build step is required.

If you'd rather not add a new third-party dependency, the upstream
noctalia-shell decodes through a vendored Wuffs (https://github.com/google/wuffs)
instead; swap the include in `image_decoder.cc` and reimplement
`decodeRasterImage` against Wuffs's C API if you want bit-for-bit parity with
the full shell's decoder. For a wallpaper color extractor the difference is
not meaningful — PNG decoding is lossless either way, and JPEG's IDCT
rounding differences between decoders don't move the extracted palette in
practice.

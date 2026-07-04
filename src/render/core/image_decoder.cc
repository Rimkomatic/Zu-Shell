#include "render/core/image_decoder.h"

#include <limits>

// Vendored single-header decoder — see third_party/stb/README.md for how to
// fetch it. Only this translation unit may define STB_IMAGE_IMPLEMENTATION.
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO // we only ever decode from an in-memory buffer
#include "stb_image.h"

namespace {

  std::string stbFailureReason() {
    const char* reason = stbi_failure_reason();
    return reason != nullptr ? std::string(reason) : std::string("unknown decode error");
  }

} // namespace

std::expected<DecodedRasterImage, std::string>
decodeRasterImage(const std::uint8_t* data, std::size_t size) {
  if (data == nullptr || size == 0) {
    return std::unexpected("empty image buffer");
  }
  if (size > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
    return std::unexpected("image buffer too large");
  }

  int width = 0;
  int height = 0;
  int sourceChannels = 0;
  // Force 4 channels so the caller always gets RGBA8, regardless of whether
  // the source was e.g. a paletted PNG or a 3-channel JPEG.
  unsigned char* pixels =
      stbi_load_from_memory(data, static_cast<int>(size), &width, &height, &sourceChannels, 4);
  if (pixels == nullptr) {
    return std::unexpected("failed to decode image: " + stbFailureReason());
  }

  DecodedRasterImage out;
  out.width = width;
  out.height = height;
  const auto byteCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4U;
  out.pixels.assign(pixels, pixels + byteCount);
  stbi_image_free(pixels);
  return out;
}

std::expected<DecodedRasterAnimation, std::string>
decodeAnimatedGif(const std::uint8_t* /*data*/, std::size_t /*size*/, int /*maxFrames*/, std::size_t /*maxRgbaBytes*/) {
  // Animated wallpapers aren't part of the standalone color-extraction path
  // (loadAndResize only ever needs a single still frame). Wire this up with
  // stbi_load_gif_from_memory if you need it later.
  return std::unexpected("animated GIF decoding is not implemented in this standalone build");
}

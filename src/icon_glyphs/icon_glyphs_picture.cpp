// A glyph's file as pixels (icon_glyphs_picture.h). C++17.
#include "icon_glyphs_picture.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

// A mod that has these libraries' code in another file already builds this one with
// ICON_GLYPHS_PICTURE_NO_LIBRARIES.
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#pragma GCC diagnostic ignored "-Wpedantic"
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#if !defined(ICON_GLYPHS_PICTURE_NO_LIBRARIES)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#endif
#include "stb_image.h"
#include "nanosvg.h"
#include "nanosvgrast.h"
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

namespace {

constexpr int kLargestSide = 4096;

struct Shape {
    int width = 0, height = 0;
    std::vector<unsigned char> alpha;
    float view_width = 0.0f, view_height = 0.0f;  // the view box in it, from its top left
    unsigned char at(int x, int y) const {
        return x < 0 || y < 0 || x >= width || y >= height
                   ? static_cast<unsigned char>(0)
                   : alpha[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)];
    }
};

Shape shape(const unsigned char* rgba, int width, int height) {
    Shape s;
    s.width = width;
    s.height = height;
    s.view_width = static_cast<float>(width);
    s.view_height = static_cast<float>(height);
    s.alpha.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    for (std::size_t i = 0; i < s.alpha.size(); ++i) {
        s.alpha[i] = rgba[i * 4 + 3];
    }
    return s;
}

// The drawing at `side` pixels for its longer side.
bool from_svg(std::vector<char> text, int side, Shape& out) {
    text.push_back('\0');
    const std::unique_ptr<NSVGimage, decltype(&nsvgDelete)> image(nsvgParse(text.data(), "px", 96.0f), &nsvgDelete);
    if (!image || image->shapes == nullptr || image->width <= 0.0f || image->height <= 0.0f) {
        return false;
    }
    const std::unique_ptr<NSVGrasterizer, decltype(&nsvgDeleteRasterizer)> raster(nsvgCreateRasterizer(), &nsvgDeleteRasterizer);
    if (!raster) {
        return false;
    }
    std::vector<unsigned char> rgba(static_cast<std::size_t>(side) * static_cast<std::size_t>(side) * 4);
    const float scale = static_cast<float>(side) / std::max(image->width, image->height);
    nsvgRasterize(raster.get(), image.get(), 0.0f, 0.0f, scale, rgba.data(), side, side, side * 4);
    out = shape(rgba.data(), side, side);
    out.view_width = image->width * scale;
    out.view_height = image->height * scale;
    return true;
}

bool from_png(const std::vector<char>& bytes, Shape& out) {
    int width = 0, height = 0, channels = 0;
    const auto* const data = reinterpret_cast<const unsigned char*>(bytes.data());
    const int size = static_cast<int>(bytes.size());
    if (stbi_info_from_memory(data, size, &width, &height, &channels) == 0 || width > kLargestSide || height > kLargestSide) {
        return false;
    }
    const std::unique_ptr<unsigned char, decltype(&stbi_image_free)> rgba(stbi_load_from_memory(data, size, &width, &height, &channels, 4),
                                                                          &stbi_image_free);
    if (!rgba) {
        return false;
    }
    out = shape(rgba.get(), width, height);
    return true;
}

}  // namespace

extern "C" int icon_glyphs_picture(const char* file, int side, uint8_t* rgba) { return icon_glyphs_picture_crop(file, side, 1, rgba); }

extern "C" int icon_glyphs_picture_crop(const char* file, int side, int crop, uint8_t* rgba) {
    if (file == nullptr || rgba == nullptr || side < 1 || side > kLargestSide) {
        return 0;
    }
    try {
        std::ifstream in(std::filesystem::u8path(file), std::ios::binary);
        const std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (bytes.empty() || bytes.size() > 64u * 1024u * 1024u) {
            return 0;
        }
        const bool png = bytes.size() > 4 && std::memcmp(bytes.data(), "\x89PNG", 4) == 0;
        Shape s;
        // An SVG is drawn at twice the size: the shape seldom fills its view box.
        if (!(png ? from_png(bytes, s) : from_svg(bytes, std::min(side * 2, kLargestSide), s))) {
            return 0;
        }
        if (crop == 0) {
            // An SVG's drawing may go on below or beside its view box: that is not part of the picture.
            for (int y = 0; y < s.height; ++y) {
                for (int x = 0; x < s.width; ++x) {
                    if (static_cast<float>(x) >= s.view_width || static_cast<float>(y) >= s.view_height) {
                        s.alpha[static_cast<std::size_t>(y) * static_cast<std::size_t>(s.width) + static_cast<std::size_t>(x)] = 0;
                    }
                }
            }
        }
        int left = s.width, top = s.height, right = -1, bottom = -1;
        for (int y = 0; y < s.height; ++y) {
            for (int x = 0; x < s.width; ++x) {
                if (s.at(x, y) != 0) {
                    left = std::min(left, x);
                    right = std::max(right, x);
                    top = std::min(top, y);
                    bottom = std::max(bottom, y);
                }
            }
        }
        if (right < left) {
            return 0;
        }
        // What is fitted to the square: the shape, or the whole view box.
        float from_x = static_cast<float>(left), from_y = static_cast<float>(top);
        float width = static_cast<float>(right - left + 1), height = static_cast<float>(bottom - top + 1);
        if (crop == 0) {
            from_x = from_y = 0.0f;
            width = s.view_width;
            height = s.view_height;
        }
        // Each pixel is the mean of the shape under it (4 x 4 points, each between its four neighbours).
        const float step = std::max(width, height) / static_cast<float>(side);
        const float x0 = from_x + (width - step * static_cast<float>(side)) / 2.0f;
        const float y0 = from_y + (height - step * static_cast<float>(side)) / 2.0f;
        for (int y = 0; y < side; ++y) {
            for (int x = 0; x < side; ++x) {
                float sum = 0.0f;
                for (int k = 0; k < 16; ++k) {
                    const float sx = x0 + step * (static_cast<float>(x) + (static_cast<float>(k % 4) + 0.5f) / 4.0f) - 0.5f;
                    const float sy = y0 + step * (static_cast<float>(y) + (static_cast<float>(k / 4) + 0.5f) / 4.0f) - 0.5f;
                    const float fx = std::floor(sx), fy = std::floor(sy), tx = sx - fx, ty = sy - fy;
                    const int ix = static_cast<int>(fx), iy = static_cast<int>(fy);
                    sum += (static_cast<float>(s.at(ix, iy)) * (1.0f - tx) + static_cast<float>(s.at(ix + 1, iy)) * tx) * (1.0f - ty) +
                           (static_cast<float>(s.at(ix, iy + 1)) * (1.0f - tx) + static_cast<float>(s.at(ix + 1, iy + 1)) * tx) * ty;
                }
                uint8_t* const pixel = rgba + (static_cast<std::size_t>(y) * static_cast<std::size_t>(side) + static_cast<std::size_t>(x)) * 4;
                pixel[0] = pixel[1] = pixel[2] = 255;
                pixel[3] = static_cast<uint8_t>(std::min(255.0f, sum / 16.0f + 0.5f));
            }
        }
        return 1;
    } catch (...) {
        return 0;
    }
}

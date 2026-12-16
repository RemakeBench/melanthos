#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace polis {

// Display-referred, interleaved 8-bit sRGB, first scanline at top.
struct Image {
    int w{},h{};
    std::vector<uint8_t> rgb;
};

Image readPNG(const std::filesystem::path& file);
void writePNG(const std::filesystem::path& file,const Image& image);
Image crop(const Image& image,int x,int y,int w,int h);
Image resize(const Image& image,int w,int h);
Image compare(const Image& reference,const Image& image,int panelWidth=0);
Image sheet(const std::vector<std::filesystem::path>& files,int columns,int panelWidth);

} // namespace polis

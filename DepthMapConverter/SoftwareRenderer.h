#pragma once
#include "Config.h"
#include <vector>
#include <cstdint>

struct Image
{
    int width=0;
    int height=0;
    std::vector<unsigned char> rgb;
    size_t visiblePixels=0;
};

Image renderImage(const Mesh& mesh, const Config& config);
uint64_t imageChecksum(const Image& image);

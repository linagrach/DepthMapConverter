#pragma once

#include <string>
#include <vector>

struct DepthMap
{
    int height = 0;
    int width = 0;
    std::vector<double> data;
};

bool readDepthMap(const std::string& fileName, DepthMap& depthMap);
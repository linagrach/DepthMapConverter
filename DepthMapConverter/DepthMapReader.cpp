#include "DepthMapReader.h"

#include <fstream>
#include <iostream>

bool readDepthMap(const std::string& fileName, DepthMap& depthMap)
{
    std::ifstream file(fileName, std::ios::binary);

    if (!file.is_open())
    {
        std::cerr << "Failed to open file: " << fileName << std::endl;
        return false;
    }

    double heightValue = 0.0;
    double widthValue = 0.0;

    file.read(reinterpret_cast<char*>(&heightValue), sizeof(double));
    file.read(reinterpret_cast<char*>(&widthValue), sizeof(double));

    if (!file)
    {
        std::cerr << "Failed to read depth map size." << std::endl;
        return false;
    }

    depthMap.height = static_cast<int>(heightValue);
    depthMap.width = static_cast<int>(widthValue);

    if (depthMap.height <= 0 || depthMap.width <= 0)
    {
        std::cerr << "Invalid depth map size." << std::endl;
        return false;
    }

    const size_t count =
        static_cast<size_t>(depthMap.height) *
        static_cast<size_t>(depthMap.width);

    depthMap.data.resize(count);

    file.read(
        reinterpret_cast<char*>(depthMap.data.data()),
        count * sizeof(double)
    );

    if (!file)
    {
        std::cerr << "Failed to read depth map data." << std::endl;
        return false;
    }

    return true;
}
#pragma once
#include <string>
#include "Mesh.h"

struct ReflectionSettings
{
    std::string type;
    Vertex color;
    double ambient;
    double diffuse;
    double specular;
    double shininess;
    double roughnessDegrees;
};

struct LightSettings
{
    Vertex direction;
    Vertex color;
    double intensity;
};

struct CameraSettings
{
    Vertex position;
    Vertex target;
    Vertex up;
    double orthoHeight;
};

struct Config
{
    std::string inputFile;
    std::string outputFile;
    std::string outputFormat;
    ReflectionSettings reflection;
    LightSettings light;
    CameraSettings camera;
    int width;
    int height;
};

Config loadConfig(const std::string& fileName);

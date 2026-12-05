#pragma once

#include <vector>

struct Vertex
{
    double x;
    double y;
    double z;
};

struct Triangle
{
    int v1;
    int v2;
    int v3;

    Vertex normal;
};

struct Mesh
{
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
};
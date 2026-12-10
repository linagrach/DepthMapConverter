#pragma once
#include "Mesh.h"
#include <cmath>
#include <algorithm>

inline Vertex add(Vertex a, Vertex b)
{
    return {a.x+b.x, a.y+b.y, a.z+b.z};
}
inline Vertex sub(Vertex a, Vertex b)
{
    return {a.x-b.x, a.y-b.y, a.z-b.z};
}
inline Vertex mul(Vertex a, double s)
{
    return {a.x*s, a.y*s, a.z*s};
}
inline double dot(Vertex a, Vertex b)
{
    return a.x*b.x+a.y*b.y+a.z*b.z;
}
inline Vertex cross(Vertex a, Vertex b)
{
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
inline double magnitude(Vertex a)
{
    return std::sqrt(dot(a,a));
}
inline Vertex unit(Vertex a)
{
    double n = magnitude(a);
    return n > 1e-12 ? mul(a,1.0/n) : Vertex{0,0,0};
}
inline double clamp01(double x)
{
    return std::clamp(x,0.0,1.0);
}

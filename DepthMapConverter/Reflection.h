#pragma once
#include "Config.h"

double lambert(Vertex normal, Vertex light);
double phong(Vertex normal, Vertex light, Vertex view, double shininess);
double orenNayar(Vertex normal, Vertex light, Vertex view, double roughnessDegrees);
Vertex shadePixel(Vertex normal, Vertex light, Vertex view, const Config& config);

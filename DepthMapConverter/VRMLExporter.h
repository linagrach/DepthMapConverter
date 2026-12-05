#pragma once

#include <string>

#include "Mesh.h"

bool exportToVRML(
    const std::string& fileName,
    const Mesh& mesh
);
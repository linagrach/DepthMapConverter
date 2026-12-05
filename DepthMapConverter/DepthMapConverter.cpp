#include <iostream>

#include "DepthMapReader.h"
#include "Triangulation.h"
#include "OpenGLViewer.h"
#include "VRMLExporter.h"

int main(int argc, char** argv)
{
    DepthMap depthMap;

    const std::string inputFileName =
        "Data/DepthMap_7.dat";

    const std::string outputFileName =
        "output_variant7.vrml";

    // 1. Чтение исходной карты глубины.
    if (!readDepthMap(inputFileName, depthMap))
    {
        std::cerr
            << "Error reading depth map."
            << std::endl;

        return 1;
    }

    // 2. Триангуляция данных из памяти.
    Mesh mesh =
        triangulateDepthMap(depthMap);

    // 3. Вывод информации о результате.
    std::cout
        << "Depth map loaded successfully."
        << std::endl;

    std::cout
        << "Height: "
        << depthMap.height
        << std::endl;

    std::cout
        << "Width: "
        << depthMap.width
        << std::endl;

    std::cout
        << "Vertices: "
        << mesh.vertices.size()
        << std::endl;

    std::cout
        << "Triangles: "
        << mesh.triangles.size()
        << std::endl;

    std::cout << std::endl;

    // 4. Экспорт готовой геометрии в VRML.
    if (!exportToVRML(
        outputFileName,
        mesh))
    {
        std::cerr
            << "VRML export failed."
            << std::endl;

        return 1;
    }

    // 5. Визуализация той же геометрии через OpenGL.
    runOpenGLViewer(
        argc,
        argv,
        mesh
    );

    return 0;
}
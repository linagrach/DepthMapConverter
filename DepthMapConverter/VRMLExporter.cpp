#include "VRMLExporter.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>


bool exportToVRML(
    const std::string& fileName,
    const Mesh& mesh)
{
    std::ofstream file(fileName);

    if (!file.is_open())
    {
        std::cerr
            << "Failed to create VRML file: "
            << fileName
            << std::endl;

        return false;
    }

    // Используем точку как разделитель дробной части
    // независимо от системной локали Windows.
    file.imbue(std::locale::classic());

    file << std::fixed << std::setprecision(6);


    // --------------------------------------------------------
    // Заголовок VRML 1.0 ASCII
    // --------------------------------------------------------

    file << "#VRML V1.0 ascii\n\n";


    // --------------------------------------------------------
    // Корневой узел сцены
    // --------------------------------------------------------

    file << "Separator {\n";


    // --------------------------------------------------------
    // Материал поверхности
    // --------------------------------------------------------

    file << "    Material {\n";
    file << "        diffuseColor 0.25 0.75 1.0\n";
    file << "    }\n\n";


    // --------------------------------------------------------
    // Координаты всех вершин
    // --------------------------------------------------------

    file << "    Coordinate3 {\n";
    file << "        point [\n";

    for (size_t i = 0; i < mesh.vertices.size(); ++i)
    {
        const Vertex& vertex = mesh.vertices[i];

        file
            << "            "
            << vertex.x << " "
            << vertex.y << " "
            << vertex.z;

        if (i + 1 < mesh.vertices.size())
            file << ",";

        file << "\n";
    }

    file << "        ]\n";
    file << "    }\n\n";


    // --------------------------------------------------------
    // Треугольные грани
    // --------------------------------------------------------

    file << "    IndexedFaceSet {\n";
    file << "        coordIndex [\n";

    for (size_t i = 0; i < mesh.triangles.size(); ++i)
    {
        const Triangle& triangle = mesh.triangles[i];

        file
            << "            "
            << triangle.v1 << ", "
            << triangle.v2 << ", "
            << triangle.v3 << ", -1";

        if (i + 1 < mesh.triangles.size())
            file << ",";

        file << "\n";
    }

    file << "        ]\n";
    file << "    }\n";


    file << "}\n";


    if (!file)
    {
        std::cerr
            << "Error while writing VRML file."
            << std::endl;

        return false;
    }

    file.close();

    std::cout
        << "VRML export completed successfully."
        << std::endl;

    std::cout
        << "Output file: "
        << fileName
        << std::endl;

    return true;
}
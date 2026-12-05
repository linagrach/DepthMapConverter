#include "Triangulation.h"

#include <cmath>

static Vertex calculateNormal(
    const Vertex& p1,
    const Vertex& p2,
    const Vertex& p3)
{
    Vertex u
    {
        p2.x - p1.x,
        p2.y - p1.y,
        p2.z - p1.z
    };

    Vertex v
    {
        p3.x - p1.x,
        p3.y - p1.y,
        p3.z - p1.z
    };

    Vertex normal
    {
        u.y * v.z - u.z * v.y,
        u.z * v.x - u.x * v.z,
        u.x * v.y - u.y * v.x
    };

    const double length = std::sqrt(
        normal.x * normal.x +
        normal.y * normal.y +
        normal.z * normal.z
    );

    if (length > 1e-12)
    {
        normal.x /= length;
        normal.y /= length;
        normal.z /= length;
    }
    else
    {
        normal = { 0.0, 0.0, 1.0 };
    }

    return normal;
}


static void addTriangle(
    Mesh& mesh,
    int v1,
    int v2,
    int v3)
{
    Triangle triangle;

    triangle.v1 = v1;
    triangle.v2 = v2;
    triangle.v3 = v3;

    triangle.normal = calculateNormal(
        mesh.vertices[v1],
        mesh.vertices[v2],
        mesh.vertices[v3]
    );

    mesh.triangles.push_back(triangle);
}


Mesh triangulateDepthMap(const DepthMap& depthMap)
{
    Mesh mesh;

    if (depthMap.width < 2 || depthMap.height < 2)
        return mesh;

    // Для каждой позиции исходной карты хранится индекс
    // соответствующей вершины в новой структуре Mesh.
    //
    // Значение -1 означает, что точка имеет нулевую глубину
    // и не принадлежит поверхности объекта.
    std::vector<int> vertexIndices(
        static_cast<size_t>(depthMap.width) *
        static_cast<size_t>(depthMap.height),
        -1
    );


    // --------------------------------------------------------
    // Этап 1. Формирование массива вершин
    // --------------------------------------------------------

    for (int y = 0; y < depthMap.height; ++y)
    {
        for (int x = 0; x < depthMap.width; ++x)
        {
            const int mapIndex =
                y * depthMap.width + x;

            const double z =
                depthMap.data[mapIndex];

            // Нулевая глубина считается фоном.
            if (z == 0.0)
                continue;

            Vertex vertex;

            vertex.x = static_cast<double>(x);
            vertex.y = static_cast<double>(y);
            vertex.z = z;

            vertexIndices[mapIndex] =
                static_cast<int>(mesh.vertices.size());

            mesh.vertices.push_back(vertex);
        }
    }


    // --------------------------------------------------------
    // Этап 2. Триангуляция регулярной сетки
    // --------------------------------------------------------
    //
    // Для каждой ячейки 2x2 используются четыре точки:
    //
    // A -------- B
    // |          |
    // |          |
    // D -------- C
    //
    // Возможные случаи:
    //
    // 4 валидные точки -> 2 треугольника
    // 3 валидные точки -> 1 треугольник
    // меньше 3         -> ячейка пропускается
    //
    // --------------------------------------------------------

    for (int y = 0; y < depthMap.height - 1; ++y)
    {
        for (int x = 0; x < depthMap.width - 1; ++x)
        {
            const int indexA =
                y * depthMap.width + x;

            const int indexB =
                y * depthMap.width + (x + 1);

            const int indexC =
                (y + 1) * depthMap.width + (x + 1);

            const int indexD =
                (y + 1) * depthMap.width + x;


            const int vertexA =
                vertexIndices[indexA];

            const int vertexB =
                vertexIndices[indexB];

            const int vertexC =
                vertexIndices[indexC];

            const int vertexD =
                vertexIndices[indexD];


            const bool hasA = vertexA != -1;
            const bool hasB = vertexB != -1;
            const bool hasC = vertexC != -1;
            const bool hasD = vertexD != -1;


            const int validCount =
                static_cast<int>(hasA) +
                static_cast<int>(hasB) +
                static_cast<int>(hasC) +
                static_cast<int>(hasD);


            // ------------------------------------------------
            // Случай 1. Все четыре точки существуют.
            // Квад разбивается на два треугольника.
            // ------------------------------------------------

            if (validCount == 4)
            {
                addTriangle(
                    mesh,
                    vertexA,
                    vertexB,
                    vertexC
                );

                addTriangle(
                    mesh,
                    vertexA,
                    vertexC,
                    vertexD
                );
            }


            // ------------------------------------------------
            // Случай 2. Из четырёх точек существует ровно три.
            // Формируем один треугольник.
            // ------------------------------------------------

            else if (validCount == 3)
            {
                if (!hasA)
                {
                    // B-C-D
                    addTriangle(
                        mesh,
                        vertexB,
                        vertexC,
                        vertexD
                    );
                }

                else if (!hasB)
                {
                    // A-C-D
                    addTriangle(
                        mesh,
                        vertexA,
                        vertexC,
                        vertexD
                    );
                }

                else if (!hasC)
                {
                    // A-B-D
                    addTriangle(
                        mesh,
                        vertexA,
                        vertexB,
                        vertexD
                    );
                }

                else if (!hasD)
                {
                    // A-B-C
                    addTriangle(
                        mesh,
                        vertexA,
                        vertexB,
                        vertexC
                    );
                }
            }

            // Если валидных точек меньше трёх,
            // ячейка не может образовать треугольную грань
            // и просто пропускается.
        }
    }

    return mesh;
}
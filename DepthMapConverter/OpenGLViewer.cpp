#include "OpenGLViewer.h"

#include <GL/freeglut.h>

#include <algorithm>
#include <limits>

static const Mesh* currentMesh = nullptr;

static double centerX = 0.0;
static double centerY = 0.0;
static double centerZ = 0.0;
static double modelScale = 1.0;

// Параметры интерактивного управления.
static float angleX = 55.0f;
static float angleY = -25.0f;
static float zoom = 1.0f;

static bool wireframeMode = false;

static bool isDragging = false;
static int lastMouseX = 0;
static int lastMouseY = 0;


// ------------------------------------------------------------
// Расчёт центра и масштаба модели
// ------------------------------------------------------------

static void calculateModelParameters()
{
    if (currentMesh == nullptr || currentMesh->vertices.empty())
        return;

    double minX = std::numeric_limits<double>::max();
    double minY = std::numeric_limits<double>::max();
    double minZ = std::numeric_limits<double>::max();

    double maxX = std::numeric_limits<double>::lowest();
    double maxY = std::numeric_limits<double>::lowest();
    double maxZ = std::numeric_limits<double>::lowest();

    for (const Vertex& vertex : currentMesh->vertices)
    {
        minX = std::min(minX, vertex.x);
        minY = std::min(minY, vertex.y);
        minZ = std::min(minZ, vertex.z);

        maxX = std::max(maxX, vertex.x);
        maxY = std::max(maxY, vertex.y);
        maxZ = std::max(maxZ, vertex.z);
    }

    centerX = (minX + maxX) / 2.0;
    centerY = (minY + maxY) / 2.0;
    centerZ = (minZ + maxZ) / 2.0;

    const double sizeX = maxX - minX;
    const double sizeY = maxY - minY;
    const double sizeZ = maxZ - minZ;

    const double maxSize = std::max({ sizeX, sizeY, sizeZ });

    if (maxSize > 0.0)
        modelScale = 2.0 / maxSize;
}


// ------------------------------------------------------------
// Отрисовка
// ------------------------------------------------------------

static void display()
{
    glClearColor(0.12f, 0.14f, 0.18f, 1.0f);

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Немного отдаляем модель.
    glTranslatef(0.0f, 0.0f, -3.0f);

    // Поворот, задаваемый пользователем.
    glRotatef(angleX, 1.0f, 0.0f, 0.0f);
    glRotatef(angleY, 0.0f, 0.0f, 1.0f);

    // Общий масштаб модели + масштабирование колесиком.
    const float finalScale =
        static_cast<float>(modelScale) * zoom;

    glScalef(
        finalScale,
        finalScale,
        finalScale
    );

    // Перемещаем центр модели в начало координат.
    glTranslatef(
        static_cast<float>(-centerX),
        static_cast<float>(-centerY),
        static_cast<float>(-centerZ)
    );

    // Переключение сплошного и каркасного режимов.
    if (wireframeMode)
    {
        glPolygonMode(
            GL_FRONT_AND_BACK,
            GL_LINE
        );
    }
    else
    {
        glPolygonMode(
            GL_FRONT_AND_BACK,
            GL_FILL
        );
    }

    glColor3f(0.25f, 0.75f, 1.0f);

    glBegin(GL_TRIANGLES);

    for (const Triangle& triangle : currentMesh->triangles)
    {
        const Vertex& v1 =
            currentMesh->vertices[triangle.v1];

        const Vertex& v2 =
            currentMesh->vertices[triangle.v2];

        const Vertex& v3 =
            currentMesh->vertices[triangle.v3];

        glNormal3d(
            triangle.normal.x,
            triangle.normal.y,
            triangle.normal.z
        );

        glVertex3d(v1.x, v1.y, v1.z);
        glVertex3d(v2.x, v2.y, v2.z);
        glVertex3d(v3.x, v3.y, v3.z);
    }

    glEnd();

    glutSwapBuffers();
}


// ------------------------------------------------------------
// Изменение размера окна
// ------------------------------------------------------------

static void reshape(int width, int height)
{
    if (height == 0)
        height = 1;

    glViewport(
        0,
        0,
        width,
        height
    );

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    const double aspect =
        static_cast<double>(width) /
        static_cast<double>(height);

    if (aspect >= 1.0)
    {
        glOrtho(
            -1.5 * aspect,
            1.5 * aspect,
            -1.5,
            1.5,
            0.1,
            10.0
        );
    }
    else
    {
        glOrtho(
            -1.5,
            1.5,
            -1.5 / aspect,
            1.5 / aspect,
            0.1,
            10.0
        );
    }

    glMatrixMode(GL_MODELVIEW);
}


// ------------------------------------------------------------
// Освещение
// ------------------------------------------------------------

static void initLighting()
{
    glEnable(GL_DEPTH_TEST);

    // Нормали остаются единичными после масштабирования модели.
    glEnable(GL_NORMALIZE);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glEnable(GL_COLOR_MATERIAL);

    glColorMaterial(
        GL_FRONT_AND_BACK,
        GL_AMBIENT_AND_DIFFUSE
    );

    glLightModeli(
        GL_LIGHT_MODEL_TWO_SIDE,
        GL_TRUE
    );

    const GLfloat lightPosition[] =
    {
        0.0f,
        0.0f,
        3.0f,
        1.0f
    };

    const GLfloat lightAmbient[] =
    {
        0.20f,
        0.20f,
        0.20f,
        1.0f
    };

    const GLfloat lightDiffuse[] =
    {
        0.75f,
        0.75f,
        0.75f,
        1.0f
    };

    glLightfv(
        GL_LIGHT0,
        GL_POSITION,
        lightPosition
    );

    glLightfv(
        GL_LIGHT0,
        GL_AMBIENT,
        lightAmbient
    );

    glLightfv(
        GL_LIGHT0,
        GL_DIFFUSE,
        lightDiffuse
    );
}


// ------------------------------------------------------------
// Клавиатура
// ------------------------------------------------------------

static void keyboard(
    unsigned char key,
    int x,
    int y)
{
    switch (key)
    {
        // W - переключение каркасного режима.
    case 'w':
    case 'W':

        wireframeMode = !wireframeMode;

        break;


        // R - возврат исходного ракурса.
    case 'r':
    case 'R':

        angleX = 55.0f;
        angleY = -25.0f;
        zoom = 1.0f;

        break;


        // + - приближение.
    case '+':
    case '=':

        zoom *= 1.1f;

        break;


        // - - отдаление.
    case '-':
    case '_':

        zoom /= 1.1f;

        break;


        // Esc - выход.
    case 27:

        glutLeaveMainLoop();

        return;
    }

    glutPostRedisplay();
}


// ------------------------------------------------------------
// Нажатие кнопок мыши
// ------------------------------------------------------------

static void mouseButton(
    int button,
    int state,
    int x,
    int y)
{
    // ЛКМ - начало или завершение вращения.
    if (button == GLUT_LEFT_BUTTON)
    {
        if (state == GLUT_DOWN)
        {
            isDragging = true;

            lastMouseX = x;
            lastMouseY = y;
        }
        else
        {
            isDragging = false;
        }
    }
}


// ------------------------------------------------------------
// Движение мыши при зажатой ЛКМ
// ------------------------------------------------------------

static void mouseMotion(
    int x,
    int y)
{
    if (!isDragging)
        return;

    const int deltaX = x - lastMouseX;
    const int deltaY = y - lastMouseY;

    angleY +=
        static_cast<float>(deltaX) * 0.5f;

    angleX +=
        static_cast<float>(deltaY) * 0.5f;

    lastMouseX = x;
    lastMouseY = y;

    glutPostRedisplay();
}


// ------------------------------------------------------------
// Колесо мыши
// ------------------------------------------------------------

static void mouseWheel(
    int wheel,
    int direction,
    int x,
    int y)
{
    if (direction > 0)
    {
        // Приближение.
        zoom *= 1.1f;
    }
    else
    {
        // Отдаление.
        zoom /= 1.1f;
    }

    // Не даём модели стать слишком маленькой
    // или чрезмерно большой.
    zoom = std::max(
        0.1f,
        std::min(zoom, 10.0f)
    );

    glutPostRedisplay();
}


// ------------------------------------------------------------
// Запуск OpenGL
// ------------------------------------------------------------

void runOpenGLViewer(
    int argc,
    char** argv,
    const Mesh& mesh)
{
    currentMesh = &mesh;

    calculateModelParameters();

    glutInit(
        &argc,
        argv
    );

    glutInitDisplayMode(
        GLUT_DOUBLE |
        GLUT_RGB |
        GLUT_DEPTH
    );

    glutInitWindowSize(
        1000,
        800
    );

    glutInitWindowPosition(
        100,
        100
    );

    glutCreateWindow(
        "Depth Map - OpenGL Viewer"
    );

    // После закрытия окна возвращаемся из glutMainLoop().
    glutSetOption(
        GLUT_ACTION_ON_WINDOW_CLOSE,
        GLUT_ACTION_GLUTMAINLOOP_RETURNS
    );

    initLighting();

    // Функции обратного вызова.
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);

    glutKeyboardFunc(keyboard);

    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);
    glutMouseWheelFunc(mouseWheel);

    glutMainLoop();
}
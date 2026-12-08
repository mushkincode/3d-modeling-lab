// Модуль окна просмотра: окно GLUT, мышь и клавиатура
#pragma once
#include "renderer.h"

class Viewer {
public:
    // source - оболочка из карты глубины, fromFile - оболочка, прочитанная из выходного файла
    static void run(int& argc, char** argv, const MeshRenderer& source,
                    const MeshRenderer* fromFile);
};

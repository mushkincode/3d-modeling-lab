// Модуль отрисовки оболочки средствами OpenGL (без окна и обработки ввода)
#pragma once
#include <vector>
#include "mesh.h"

struct Camera {
    float rotX = -35, rotY = 0;  // углы поворота
    float distance = 2.2f;       // удаление камеры (в радиусах сцены)
    bool wire = false, ortho = false;  // каркас, ортогональная проекция
};

class MeshRenderer {
public:
    void setMesh(const Mesh& mesh);  // подготовка массивов для OpenGL
    bool empty() const { return indices_.empty(); }
    static void initGL();
    void render(const Camera& cam, int width, int height) const;

private:
    void drawArrays(bool useColors) const;
    void drawAxes() const;
    std::vector<float> vertices_, normals_, colors_;  // по 3 числа на точку
    std::vector<unsigned> indices_;  // по 3 индекса на полигон
    float min_[3] = {0, 0, 0}, max_[3] = {0, 0, 0};  // габаритный контейнер
};

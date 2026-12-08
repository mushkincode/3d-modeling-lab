// Модуль нормалей: нормали полигонов и усреднённые нормали вершин оболочки
#pragma once
#include <vector>
#include "mesh.h"
#include "vec3.h"

Vec3 toVec3(const Point& p);

// Нормаль полигона: векторное произведение рёбер (длина равна удвоенной площади)
Vec3 polygonNormal(const Mesh& mesh, const Polygon& polygon);

// Нормаль вершины: нормированная сумма нормалей смежных полигонов
// (вклад полигона пропорционален его площади)
std::vector<Vec3> computeVertexNormals(const Mesh& mesh);

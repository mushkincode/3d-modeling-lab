// Модуль формирования изображения: программная растеризация оболочки
// с z-буфером и расчётом цвета каждого пикселя по модели отражения
#pragma once
#include <vector>
#include "config.h"
#include "image.h"
#include "mesh.h"
#include "reflection.h"

class Rasterizer {
public:
    // normals - нормали вершин; supersampling - число отсчётов на пиксель по каждой оси
    Image render(const Mesh& mesh, const std::vector<Vec3>& normals,
                 const IReflectionModel& model, const Light& light, const CameraConfig& camera,
                 int supersampling = 2) const;
};

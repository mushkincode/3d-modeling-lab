// Модуль триангуляции: построение оболочки (точки и полигоны) по карте глубины в памяти
#pragma once
#include "depth_map.h"
#include "mesh.h"

class Triangulator {
public:
    // Отсчёт с ненулевой глубиной -> точка (x = столбец, y = Height-1-строка, z = глубина).
    // Ячейка 2x2 -> 2 треугольника (или 1, если в ячейке 3 точки). Нулевая глубина - фон.
    Mesh build(const DepthMap& map) const;
};

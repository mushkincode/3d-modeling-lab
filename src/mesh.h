// Трехмерная оболочка: точки и полигоны (треугольники из индексов точек)
#pragma once
#include <cstdint>
#include <vector>

struct Point {
    double x = 0, y = 0, z = 0;
};
struct Polygon {
    uint32_t v[3] = {0, 0, 0};
};

struct Mesh {
    std::vector<Point> points;
    std::vector<Polygon> polygons;
};

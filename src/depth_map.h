// Карта глубины в памяти. С ней работают все модули после чтения,
// независимо от того, из какого источника она получена.
#pragma once
#include <cstddef>
#include <vector>

struct DepthMap {
    int width = 0, height = 0;
    std::vector<double> depth;  // Height строк по Width значений, 8 байт на значение

    double at(int row, int col) const { return depth[(size_t)row * width + col]; }
};

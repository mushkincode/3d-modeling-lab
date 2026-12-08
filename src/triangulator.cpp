#include "triangulator.h"
#include <cmath>

Mesh Triangulator::build(const DepthMap& map) const {
    Mesh m;
    const int W = map.width, H = map.height;
    std::vector<int> id((size_t)W * H, -1);  // номер точки для каждого отсчёта
    for (int r = 0; r < H; ++r)
        for (int c = 0; c < W; ++c) {
            const double d = map.at(r, c);
            if (d != 0.0 && std::isfinite(d)) {
                id[(size_t)r * W + c] = (int)m.points.size();
                m.points.push_back({(double)c, (double)(H - 1 - r), d});
            }
        }
    auto tri = [&](int a, int b, int c) {
        m.polygons.push_back({{(uint32_t)a, (uint32_t)b, (uint32_t)c}});
    };
    auto z = [&](int i) { return m.points[i].z; };
    for (int r = 0; r + 1 < H; ++r)
        for (int c = 0; c + 1 < W; ++c) {
            const int v00 = id[(size_t)r * W + c], v01 = id[(size_t)r * W + c + 1];
            const int v10 = id[(size_t)(r + 1) * W + c], v11 = id[(size_t)(r + 1) * W + c + 1];
            const int n = (v00 >= 0) + (v01 >= 0) + (v10 >= 0) + (v11 >= 0);
            if (n == 4) {  // диагональ - по меньшему перепаду глубины
                if (std::fabs(z(v01) - z(v10)) <= std::fabs(z(v00) - z(v11))) {
                    tri(v00, v10, v01);
                    tri(v01, v10, v11);
                } else {
                    tri(v00, v10, v11);
                    tri(v00, v11, v01);
                }
            } else if (n == 3) {
                if (v00 < 0)
                    tri(v01, v10, v11);
                else if (v01 < 0)
                    tri(v00, v10, v11);
                else if (v10 < 0)
                    tri(v00, v11, v01);
                else
                    tri(v00, v10, v01);
            }
        }
    // удаление точек, не вошедших ни в один полигон
    std::vector<int> remap(m.points.size(), -1);
    std::vector<Point> used;
    for (Polygon& p : m.polygons)
        for (uint32_t& i : p.v) {
            if (remap[i] < 0) {
                remap[i] = (int)used.size();
                used.push_back(m.points[i]);
            }
            i = (uint32_t)remap[i];
        }
    m.points.swap(used);
    return m;
}

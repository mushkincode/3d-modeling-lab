#include "rasterizer.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include "mesh_normals.h"

namespace {
const double kPi = 3.14;

// Система координат наблюдателя: right, up - оси изображения, forward - направление взгляда
struct View {
    Vec3 eye, right, up, forward;
    bool ortho;
    double scale;  // пикселей на единицу (ортогональная) или на тангенс угла (перспектива)
    double cx, cy;  // центр изображения
};

struct ScreenVertex {
    double x, y;  // координаты на изображении, пиксели
    double z;     // расстояние вдоль направления взгляда
};

View makeView(const CameraConfig& c, int w, int h) {
    View v;
    v.eye = c.position;
    v.forward = normalize(c.target - c.position);
    v.right = normalize(cross(v.forward, c.up));
    v.up = cross(v.right, v.forward);
    v.ortho = c.orthographic;
    v.scale = v.ortho ? h / c.viewHeight : (h / 2.0) / std::tan(c.fov * kPi / 360.0);
    v.cx = w / 2.0;
    v.cy = h / 2.0;
    return v;
}

ScreenVertex project(const View& v, Vec3 p) {
    const Vec3 d = p - v.eye;
    const double xc = dot(d, v.right), yc = dot(d, v.up), zc = dot(d, v.forward);
    const double k = v.ortho ? v.scale : v.scale / zc;
    return {v.cx + xc * k, v.cy - yc * k, zc};
}
}  // namespace

Image Rasterizer::render(const Mesh& mesh, const std::vector<Vec3>& normals,
                         const IReflectionModel& model, const Light& light,
                         const CameraConfig& camera, int ss) const {
    ss = std::max(1, ss);
    const int W = camera.width * ss, H = camera.height * ss;
    const View view = makeView(camera, W, H);
    const double nearZ = 1e-3;

    std::vector<ScreenVertex> sv(mesh.points.size());
    for (size_t i = 0; i < sv.size(); ++i) sv[i] = project(view, toVec3(mesh.points[i]));

    Image big(W, H, camera.background);
    std::vector<double> zbuf((size_t)W * H, std::numeric_limits<double>::infinity());

    for (const Polygon& t : mesh.polygons) {
        const ScreenVertex &a = sv[t.v[0]], &b = sv[t.v[1]], &c = sv[t.v[2]];
        if (!view.ortho && (a.z < nearZ || b.z < nearZ || c.z < nearZ)) continue;
        const double area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (std::fabs(area) < 1e-12) continue;
        const int x0 = std::max(0, (int)std::floor(std::min({a.x, b.x, c.x})));
        const int x1 = std::min(W - 1, (int)std::ceil(std::max({a.x, b.x, c.x})));
        const int y0 = std::max(0, (int)std::floor(std::min({a.y, b.y, c.y})));
        const int y1 = std::min(H - 1, (int)std::ceil(std::max({a.y, b.y, c.y})));
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const double px = x + 0.5, py = y + 0.5;
                // барицентрические координаты центра пикселя
                const double w0 = ((b.x - px) * (c.y - py) - (b.y - py) * (c.x - px)) / area;
                const double w1 = ((c.x - px) * (a.y - py) - (c.y - py) * (a.x - px)) / area;
                const double w2 = 1 - w0 - w1;
                if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                // перспективно-корректная интерполяция: веса делятся на глубину
                double k0 = w0, k1 = w1, k2 = w2;
                if (!view.ortho) {
                    k0 /= a.z, k1 /= b.z, k2 /= c.z;
                    const double s = k0 + k1 + k2;
                    k0 /= s, k1 /= s, k2 /= s;
                }
                const double z = k0 * a.z + k1 * b.z + k2 * c.z;
                double& zb = zbuf[(size_t)y * W + x];
                if (z >= zb) continue;
                zb = z;
                // нормаль и точка поверхности в пикселе
                Vec3 n = normalize(normals[t.v[0]] * k0 + normals[t.v[1]] * k1 +
                                   normals[t.v[2]] * k2);
                const Vec3 p = toVec3(mesh.points[t.v[0]]) * k0 +
                               toVec3(mesh.points[t.v[1]]) * k1 +
                               toVec3(mesh.points[t.v[2]]) * k2;
                const Vec3 toEye = view.ortho ? view.forward * -1.0 : normalize(view.eye - p);
                if (dot(n, toEye) < 0) n = n * -1.0;  // оболочка видна с обеих сторон
                big.at(x, y) = model.shade(n, toEye, light);
            }
    }

    // усреднение ss x ss отсчётов в один пиксель (сглаживание краёв)
    Image img(camera.width, camera.height, Vec3{});
    for (int y = 0; y < camera.height; ++y)
        for (int x = 0; x < camera.width; ++x) {
            Vec3 sum;
            for (int j = 0; j < ss; ++j)
                for (int i = 0; i < ss; ++i) sum = sum + big.at(x * ss + i, y * ss + j);
            img.at(x, y) = sum * (1.0 / (ss * ss));
        }
    return img;
}

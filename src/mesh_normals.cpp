#include "mesh_normals.h"

Vec3 toVec3(const Point& p) { return {p.x, p.y, p.z}; }

Vec3 polygonNormal(const Mesh& m, const Polygon& t) {
    const Vec3 a = toVec3(m.points[t.v[0]]), b = toVec3(m.points[t.v[1]]),
               c = toVec3(m.points[t.v[2]]);
    return cross(b - a, c - a);
}

std::vector<Vec3> computeVertexNormals(const Mesh& m) {
    std::vector<Vec3> normals(m.points.size());
    for (const Polygon& t : m.polygons) {
        const Vec3 n = polygonNormal(m, t);
        for (uint32_t i : t.v) normals[i] = normals[i] + n;
    }
    for (Vec3& n : normals) n = normalize(n);
    return normals;
}

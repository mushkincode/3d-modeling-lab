#include "mesh_io.h"
#include "path_util.h"
#include <cstdio>
#include <fstream>
#include <sstream>

bool AmfWriter::write(const Mesh& m, const std::string& path, const std::string& name) const {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return false;
    std::fprintf(f,
                 "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<amf unit=\"millimeter\" "
                 "version=\"1.1\">\n"
                 "  <metadata type=\"name\">%s</metadata>\n  <metadata "
                 "type=\"cad\">depthmap2amf (LR3, variant 4)</metadata>\n"
                 "  <object id=\"0\">\n    <metadata type=\"name\">%s</metadata>\n    "
                 "<mesh>\n      <vertices>\n",
                 name.c_str(), name.c_str());
    for (const Point& p : m.points)
        std::fprintf(
            f,
            "        "
            "<vertex><coordinates><x>%.4f</x><y>%.4f</y><z>%.4f</z></coordinates></vertex>\n",
            p.x, p.y, p.z);
    std::fputs(
        "      </vertices>\n      <volume>\n        <metadata "
        "type=\"name\">surface</metadata>\n",
        f);
    for (const Polygon& t : m.polygons)
        std::fprintf(f, "        <triangle><v1>%u</v1><v2>%u</v2><v3>%u</v3></triangle>\n",
                     t.v[0], t.v[1], t.v[2]);
    std::fputs("      </volume>\n    </mesh>\n  </object>\n</amf>\n", f);
    return std::fclose(f) == 0;
}

bool PlyWriter::write(const Mesh& m, const std::string& path, const std::string& name) const {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return false;
    std::fprintf(f,
                 "ply\nformat ascii 1.0\ncomment %s\nelement vertex %zu\nproperty double "
                 "x\nproperty double y\n"
                 "property double z\nelement face %zu\nproperty list uchar uint "
                 "vertex_indices\nend_header\n",
                 name.c_str(), m.points.size(), m.polygons.size());
    for (const Point& p : m.points) std::fprintf(f, "%.4f %.4f %.4f\n", p.x, p.y, p.z);
    for (const Polygon& t : m.polygons)
        std::fprintf(f, "3 %u %u %u\n", t.v[0], t.v[1], t.v[2]);
    return std::fclose(f) == 0;
}

// Читаются только теги x, y, z вершин и v1, v2, v3 треугольников
bool AmfReader::read(const std::string& path, Mesh& m) const {
    std::ifstream in(path);
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string s = ss.str();
    const size_t vertEnd = s.find("</vertices>");
    if (vertEnd == std::string::npos) return false;
    size_t pos = 0;
    // значение следующего тега <tag>...</tag>, начиная с позиции pos
    auto next = [&](const char* tag, std::string& val) {
        size_t a = s.find(std::string("<") + tag + ">", pos);
        if (a == std::string::npos) return false;
        a += std::string(tag).size() + 2;
        size_t b = s.find(std::string("</") + tag + ">", a);
        if (b == std::string::npos) return false;
        val = s.substr(a, b - a);
        pos = b;
        return true;
    };
    std::string x, y, z;
    for (size_t p; (p = s.find("<vertex>", pos)) != std::string::npos && p < vertEnd;) {
        pos = p;
        if (!next("x", x) || !next("y", y) || !next("z", z)) return false;
        m.points.push_back({std::stod(x), std::stod(y), std::stod(z)});
    }
    pos = vertEnd;
    std::string v[3];
    for (size_t p; (p = s.find("<triangle>", pos)) != std::string::npos;) {
        pos = p;
        if (!next("v1", v[0]) || !next("v2", v[1]) || !next("v3", v[2])) return false;
        Polygon t;
        for (int k = 0; k < 3; ++k) {
            t.v[k] = (uint32_t)std::stoul(v[k]);
            if (t.v[k] >= m.points.size()) return false;
        }
        m.polygons.push_back(t);
    }
    return !m.polygons.empty();
}

std::unique_ptr<IMeshWriter> createMeshWriter(const std::string& path) {
    const std::string ext = fileExtension(path);
    if (ext == "amf") return std::make_unique<AmfWriter>();
    if (ext == "ply") return std::make_unique<PlyWriter>();
    return nullptr;
}

std::unique_ptr<IMeshReader> createMeshReader(const std::string& path) {
    return fileExtension(path) == "amf" ? std::make_unique<AmfReader>() : nullptr;
}

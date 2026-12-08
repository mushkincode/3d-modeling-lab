#include "mesh_io.h"
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include "mesh_normals.h"

bool AmfWriter::write(const Mesh& m, const std::string& path, const std::string& name) const {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return false;
    std::fprintf(f,
                 "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<amf unit=\"millimeter\" "
                 "version=\"1.1\">\n"
                 "  <metadata type=\"name\">%s</metadata>\n  <metadata "
                 "type=\"cad\">depthmap2mesh (LR4, variant 4)</metadata>\n"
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
                 "ply\nformat ascii 1.0\ncomment %s\nelement vertex %zu\nproperty double x\n"
                 "property double y\nproperty double z\nelement face %zu\n"
                 "property list uchar uint vertex_indices\nend_header\n",
                 name.c_str(), m.points.size(), m.polygons.size());
    for (const Point& p : m.points) std::fprintf(f, "%.4f %.4f %.4f\n", p.x, p.y, p.z);
    for (const Polygon& t : m.polygons)
        std::fprintf(f, "3 %u %u %u\n", t.v[0], t.v[1], t.v[2]);
    return std::fclose(f) == 0;
}

// В STL у каждого треугольника своя нормаль и свои три вершины (без индексов)
bool StlWriter::write(const Mesh& m, const std::string& path, const std::string& name) const {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return false;
    std::fprintf(f, "solid %s\n", name.c_str());
    for (const Polygon& t : m.polygons) {
        const Vec3 n = normalize(polygonNormal(m, t));
        std::fprintf(f, "  facet normal %.6f %.6f %.6f\n    outer loop\n", n.x, n.y, n.z);
        for (uint32_t i : t.v) {
            const Point& p = m.points[i];
            std::fprintf(f, "      vertex %.4f %.4f %.4f\n", p.x, p.y, p.z);
        }
        std::fputs("    endloop\n  endfacet\n", f);
    }
    std::fprintf(f, "endsolid %s\n", name.c_str());
    return std::fclose(f) == 0;
}

// В OBJ вершины нумеруются с 1
bool ObjWriter::write(const Mesh& m, const std::string& path, const std::string& name) const {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return false;
    std::fprintf(f, "# %s\no %s\n", name.c_str(), name.c_str());
    for (const Point& p : m.points) std::fprintf(f, "v %.4f %.4f %.4f\n", p.x, p.y, p.z);
    for (const Polygon& t : m.polygons)
        std::fprintf(f, "f %u %u %u\n", t.v[0] + 1, t.v[1] + 1, t.v[2] + 1);
    return std::fclose(f) == 0;
}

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

// проверка индексов полигонов
static bool validIndices(const Mesh& m) {
    for (const Polygon& t : m.polygons)
        for (uint32_t i : t.v)
            if (i >= m.points.size()) return false;
    return !m.polygons.empty();
}

bool PlyReader::read(const std::string& path, Mesh& m) const {
    std::ifstream in(path);
    std::string word;
    size_t vertices = 0, faces = 0;
    while (in >> word && word != "end_header") {
        if (word != "element") continue;
        in >> word;
        if (word == "vertex")
            in >> vertices;
        else if (word == "face")
            in >> faces;
    }
    m.points.resize(vertices);
    for (Point& p : m.points) in >> p.x >> p.y >> p.z;
    m.polygons.resize(faces);
    for (Polygon& t : m.polygons) {
        int count = 0;
        in >> count >> t.v[0] >> t.v[1] >> t.v[2];
        if (count != 3) return false;
    }
    return !in.fail() && validIndices(m);
}

// Одинаковые вершины соседних треугольников объединяются в одну точку
bool StlReader::read(const std::string& path, Mesh& m) const {
    std::ifstream in(path);
    std::map<std::string, uint32_t> index;  // координаты вершины -> номер точки
    std::string word, x, y, z;
    Polygon t;
    int k = 0;
    while (in >> word) {
        if (word != "vertex") continue;
        in >> x >> y >> z;
        auto it = index.find(x + " " + y + " " + z);
        if (it == index.end()) {
            it = index.emplace(x + " " + y + " " + z, (uint32_t)m.points.size()).first;
            m.points.push_back({std::stod(x), std::stod(y), std::stod(z)});
        }
        t.v[k++] = it->second;
        if (k == 3) {
            m.polygons.push_back(t);
            k = 0;
        }
    }
    return k == 0 && validIndices(m);
}

bool ObjReader::read(const std::string& path, Mesh& m) const {
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        std::string kind;
        ss >> kind;
        if (kind == "v") {
            Point p;
            ss >> p.x >> p.y >> p.z;
            m.points.push_back(p);
        } else if (kind == "f") {
            Polygon t;
            for (uint32_t& i : t.v) {
                std::string item;  // "5", "5/1" или "5/1/2"
                ss >> item;
                i = (uint32_t)std::stoul(item) - 1;
            }
            m.polygons.push_back(t);
        }
    }
    return validIndices(m);
}

std::unique_ptr<IMeshWriter> createMeshWriter(const std::string& format) {
    if (format == "amf") return std::make_unique<AmfWriter>();
    if (format == "ply") return std::make_unique<PlyWriter>();
    if (format == "stl") return std::make_unique<StlWriter>();
    if (format == "obj") return std::make_unique<ObjWriter>();
    return nullptr;
}

std::unique_ptr<IMeshReader> createMeshReader(const std::string& format) {
    if (format == "amf") return std::make_unique<AmfReader>();
    if (format == "ply") return std::make_unique<PlyReader>();
    if (format == "stl") return std::make_unique<StlReader>();
    if (format == "obj") return std::make_unique<ObjReader>();
    return nullptr;
}

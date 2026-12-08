#include "depth_map_reader.h"
#include "path_util.h"
#include <cstdint>
#include <cstring>
#include <fstream>

static bool validSize(int w, int h) { return w >= 2 && h >= 2 && w <= 10000 && h <= 10000; }

bool DatDepthMapReader::read(const std::string& path, DepthMap& map) const {
    std::ifstream in(path, std::ios::binary);
    double size[2] = {0, 0};
    if (!in.read(reinterpret_cast<char*>(size), sizeof(size))) return false;
    map.height = (int)size[0];
    map.width = (int)size[1];
    if (!validSize(map.width, map.height)) return false;
    map.depth.resize((size_t)map.width * map.height);
    in.read(reinterpret_cast<char*>(map.depth.data()), map.depth.size() * sizeof(double));
    return (size_t)in.gcount() == map.depth.size() * sizeof(double);
}

bool BmpDepthMapReader::read(const std::string& path, DepthMap& map) const {
    std::ifstream in(path, std::ios::binary);
    unsigned char hdr[54];
    if (!in.read(reinterpret_cast<char*>(hdr), sizeof(hdr)) || hdr[0] != 'B' || hdr[1] != 'M')
        return false;
    auto u32 = [&](int o) {
        uint32_t v;
        std::memcpy(&v, hdr + o, 4);
        return v;
    };
    auto u16 = [&](int o) { return (uint16_t)(hdr[o] | hdr[o + 1] << 8); };
    const uint32_t dataOffset = u32(10), infoSize = u32(14);
    const int32_t w = (int32_t)u32(18), h = (int32_t)u32(22);
    const int bpp = u16(28);
    // только без сжатия, 8/24/32 бита на пиксель
    if (u32(30) != 0 || (bpp != 8 && bpp != 24 && bpp != 32)) return false;
    const int rows = h < 0 ? -h : h;
    if (!validSize(w, rows)) return false;

    std::vector<unsigned char> palette(256 * 4, 0);  // для 8 бит: B, G, R, 0
    if (bpp == 8) {
        in.seekg(14 + infoSize);
        in.read(reinterpret_cast<char*>(palette.data()), palette.size());
    }
    // длина строки выровнена до кратной 4 байтам
    const size_t stride = ((size_t)w * bpp / 8 + 3) & ~(size_t)3;
    std::vector<unsigned char> line(stride);
    map.width = w;
    map.height = rows;
    map.depth.assign((size_t)w * rows, 0.0);
    in.seekg(dataOffset);
    for (int i = 0; i < rows; ++i) {
        if (!in.read(reinterpret_cast<char*>(line.data()), stride)) return false;
        const int row = h > 0 ? rows - 1 - i : i;  // в BMP строки хранятся снизу вверх
        for (int c = 0; c < w; ++c) {
            const unsigned char* p =
                bpp == 8 ? &palette[line[c] * 4] : &line[(size_t)c * bpp / 8];
            map.depth[(size_t)row * w + c] = (p[0] + p[1] + p[2]) / 3.0;
        }
    }
    return true;
}

std::unique_ptr<IDepthMapReader> createDepthMapReader(const std::string& path) {
    const std::string ext = fileExtension(path);
    if (ext == "dat") return std::make_unique<DatDepthMapReader>();
    if (ext == "bmp") return std::make_unique<BmpDepthMapReader>();
    return nullptr;
}

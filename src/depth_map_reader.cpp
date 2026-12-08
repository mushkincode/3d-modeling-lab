#include "depth_map_reader.h"
#include <fstream>
#include "path_util.h"

bool DatDepthMapReader::read(const std::string& path, DepthMap& map) const {
    std::ifstream in(path, std::ios::binary);
    double size[2] = {0, 0};
    if (!in.read(reinterpret_cast<char*>(size), sizeof(size))) return false;
    map.height = (int)size[0];
    map.width = (int)size[1];
    if (map.width < 2 || map.height < 2 || map.width > 10000 || map.height > 10000)
        return false;
    map.depth.resize((size_t)map.width * map.height);
    in.read(reinterpret_cast<char*>(map.depth.data()), map.depth.size() * sizeof(double));
    return (size_t)in.gcount() == map.depth.size() * sizeof(double);
}

std::unique_ptr<IDepthMapReader> createDepthMapReader(const std::string& path) {
    if (fileExtension(path) == "dat") return std::make_unique<DatDepthMapReader>();
    return nullptr;
}

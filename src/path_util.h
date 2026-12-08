// Вспомогательные функции для путей к файлам
#pragma once
#include <cctype>
#include <filesystem>
#include <string>

// расширение в нижнем регистре: "map.DAT" -> "dat"
inline std::string fileExtension(const std::string& path) {
    size_t dot = path.find_last_of('.');
    std::string ext = dot == std::string::npos ? "" : path.substr(dot + 1);
    for (char& c : ext) c = (char)std::tolower((unsigned char)c);
    return ext;
}

// имя без каталога и расширения: "dir/map.dat" -> "map"
inline std::string fileStem(const std::string& path) {
    std::string base = path.substr(path.find_last_of("/\\") + 1);
    return base.substr(0, base.find_last_of('.'));
}

// путь относительно каталога файла base: ("cfg/config.json", "map.dat") -> "cfg/map.dat"
inline std::string resolvePath(const std::string& base, const std::string& path) {
    if (path.empty() || path[0] == '/' || path[0] == '\\' ||
        path.find(':') != std::string::npos)
        return path;
    const size_t slash = base.find_last_of("/\\");
    if (slash == std::string::npos) return path;
    // "cfg/../data/map.dat" -> "data/map.dat"
    return std::filesystem::path(base.substr(0, slash + 1) + path).lexically_normal().string();
}

// Вспомогательные функции для путей к файлам
#pragma once
#include <cctype>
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

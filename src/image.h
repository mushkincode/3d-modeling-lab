// Модуль изображения: растровое изображение и запись в файл BMP
#pragma once
#include <string>
#include <vector>
#include "vec3.h"

struct Image {
    int width = 0, height = 0;
    std::vector<Vec3> pixels;  // строки сверху вниз, компоненты цвета 0..1

    Image() = default;
    Image(int w, int h, Vec3 fill) : width(w), height(h), pixels((size_t)w * h, fill) {}
    Vec3& at(int x, int y) { return pixels[(size_t)y * width + x]; }
    const Vec3& at(int x, int y) const { return pixels[(size_t)y * width + x]; }
};

// BMP: 24 бита на пиксель, без сжатия
bool writeBmp(const Image& image, const std::string& path);

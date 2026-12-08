#include "image.h"
#include <algorithm>
#include <cstdint>
#include <fstream>

static unsigned char toByte(double c) {
    return (unsigned char)std::lround(std::clamp(c, 0.0, 1.0) * 255.0);
}

bool writeBmp(const Image& img, const std::string& path) {
    const uint32_t stride = ((uint32_t)img.width * 3 + 3) & ~3u;  // строка кратна 4 байтам
    const uint32_t dataSize = stride * img.height, offset = 14 + 40;
    unsigned char header[54] = {'B', 'M'};
    auto put32 = [&](int pos, uint32_t v) {
        for (int i = 0; i < 4; ++i) header[pos + i] = (unsigned char)(v >> (8 * i));
    };
    put32(2, offset + dataSize);  // размер файла
    put32(10, offset);            // смещение массива пикселей
    put32(14, 40);                // размер информационного заголовка
    put32(18, img.width);
    put32(22, img.height);        // положительная высота: строки снизу вверх
    header[26] = 1;               // число плоскостей
    header[28] = 24;              // бит на пиксель
    put32(34, dataSize);
    put32(38, 2835);              // 72 точки на дюйм
    put32(42, 2835);

    std::ofstream out(path, std::ios::binary);
    if (!out.write(reinterpret_cast<char*>(header), sizeof(header))) return false;
    std::vector<unsigned char> row(stride, 0);
    for (int y = img.height - 1; y >= 0; --y) {
        for (int x = 0; x < img.width; ++x) {
            const Vec3& c = img.at(x, y);
            row[x * 3] = toByte(c.z);  // порядок байтов в BMP: B, G, R
            row[x * 3 + 1] = toByte(c.y);
            row[x * 3 + 2] = toByte(c.x);
        }
        out.write(reinterpret_cast<char*>(row.data()), stride);
    }
    return (bool)out;
}

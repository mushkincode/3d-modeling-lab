// Программа depthmap2amf: карта глубины -> трехмерная оболочка -> файл AMF.
// main только связывает модули; обработка линейная:
// чтение источника -> карта в памяти -> триангуляция -> экспорт -> чтение файла ->
// визуализация.
#include <iostream>
#include <string>
#include "depth_map_reader.h"
#include "mesh_io.h"
#include "path_util.h"
#include "renderer.h"
#include "triangulator.h"
#include "viewer.h"

// совпадают ли число точек и полигоны двух оболочек
static bool sameTopology(const Mesh& a, const Mesh& b) {
    if (a.points.size() != b.points.size() || a.polygons.size() != b.polygons.size())
        return false;
    for (size_t i = 0; i < a.polygons.size(); ++i)
        for (int k = 0; k < 3; ++k)
            if (a.polygons[i].v[k] != b.polygons[i].v[k]) return false;
    return true;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Использование: " << argv[0] << " <карта.dat|.bmp> [выход.amf|.ply]\n";
        return 1;
    }
    const std::string input = argv[1];
    const std::string name = fileStem(input);
    const std::string output = argc > 2 ? argv[2] : name + ".amf";

    // 1. Источник -> карта глубины в памяти
    auto reader = createDepthMapReader(input);
    DepthMap map;
    if (!reader || !reader->read(input, map)) {
        std::cerr << "Не удалось прочитать карту глубины " << input << "\n";
        return 1;
    }
    std::cout << "Карта глубины " << input << ": " << map.width << " x " << map.height << "\n";

    // 2. Карта -> оболочка (точки и полигоны)
    const Mesh mesh = Triangulator().build(map);
    if (mesh.polygons.empty()) {
        std::cerr << "Карта не содержит объекта\n";
        return 1;
    }
    std::cout << "Оболочка: точек " << mesh.points.size() << ", полигонов "
              << mesh.polygons.size() << "\n";

    // 3. Экспорт оболочки в файл
    auto writer = createMeshWriter(output);
    if (!writer || !writer->write(mesh, output, name)) {
        std::cerr << "Не удалось записать " << output << "\n";
        return 1;
    }
    std::cout << "Экспорт: " << output << "\n";

    // 4. Чтение выходного файла для сравнения с исходной оболочкой
    MeshRenderer sourceView, fileView;
    sourceView.setMesh(mesh);
    auto fileReader = createMeshReader(output);
    Mesh fromFile;
    if (fileReader && fileReader->read(output, fromFile)) {
        fileView.setMesh(fromFile);
        std::cout << "Оболочка из файла "
                  << (sameTopology(mesh, fromFile) ? "совпадает" : "НЕ совпадает")
                  << " с исходной\n";
    }

    // 5. Визуализация
    std::cout << "ЛКМ - вращение, ПКМ и колесо - масштаб, W - каркас, T - вид сверху, O - "
                 "проекция, M - карта/файл\n";
    Viewer::run(argc, argv, sourceView, fileView.empty() ? nullptr : &fileView);
    return 0;
}

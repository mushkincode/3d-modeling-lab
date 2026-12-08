// Программа depthmap2mesh (ЛР4): карта глубины -> трехмерная оболочка ->
// файл оболочки и изображение объекта с освещением.
// Параметры задаются в файле JSON. main только связывает модули; обработка линейная:
// конфигурация -> карта в памяти -> триангуляция -> экспорт -> чтение файла ->
// изображение .bmp -> окно проверки оболочки.
#include <filesystem>
#include <iostream>
#include <string>
#include "config.h"
#include "depth_map_reader.h"
#include "image.h"
#include "mesh_io.h"
#include "mesh_normals.h"
#include "path_util.h"
#include "rasterizer.h"
#include "reflection.h"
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

// создание каталога для выходного файла, если его нет
static void makeParentDir(const std::string& path) {
    const std::filesystem::path dir = std::filesystem::path(path).parent_path();
    std::error_code ec;
    if (!dir.empty()) std::filesystem::create_directories(dir, ec);
}

static int fail(const std::string& message) {
    std::cerr << message << "\n";
    return 1;
}

int main(int argc, char** argv) {
    // 1. Конфигурация
    const std::string configPath = argc > 1 ? argv[1] : "config.json";
    Config cfg;
    std::string error;
    if (!loadConfig(configPath, cfg, error)) return fail("Конфигурация: " + error);

    // 2. Источник -> карта глубины в памяти
    auto reader = createDepthMapReader(cfg.input.fileName);
    DepthMap map;
    if (!reader || !reader->read(cfg.input.fileName, map))
        return fail("Не удалось прочитать карту глубины " + cfg.input.fileName);
    std::cout << "Карта глубины " << cfg.input.fileName << ": " << map.width << " x "
              << map.height << "\n";

    // 3. Карта -> оболочка (точки и полигоны)
    const Mesh mesh = Triangulator().build(map);
    if (mesh.polygons.empty()) return fail("Карта не содержит объекта");
    std::cout << "Оболочка: точек " << mesh.points.size() << ", полигонов "
              << mesh.polygons.size() << "\n";

    // 4. Экспорт оболочки в файл заданного формата
    auto writer = createMeshWriter(cfg.output.format);
    if (!writer) return fail("Неизвестный формат оболочки: " + cfg.output.format);
    makeParentDir(cfg.output.fileName);
    makeParentDir(cfg.output.imageFile);
    if (!writer->write(mesh, cfg.output.fileName, fileStem(cfg.input.fileName)))
        return fail("Не удалось записать " + cfg.output.fileName);
    std::cout << "Экспорт (" << cfg.output.format << "): " << cfg.output.fileName << "\n";

    // 5. Чтение выходного файла для сравнения с исходной оболочкой
    Mesh fromFile;
    const bool fileRead =
        createMeshReader(cfg.output.format)->read(cfg.output.fileName, fromFile);
    if (fileRead)
        std::cout << "Оболочка из файла "
                  << (sameTopology(mesh, fromFile) ? "совпадает" : "НЕ совпадает")
                  << " с исходной\n";

    // 6. Изображение объекта по модели отражения -> .bmp
    auto model = createReflectionModel(cfg.reflection);
    if (!model) return fail("Неизвестная модель отражения: " + cfg.reflection.type);
    const Light light{normalize(cfg.light.direction), cfg.light.color * cfg.light.intensity,
                      cfg.light.ambient};
    const Image image =
        Rasterizer().render(mesh, computeVertexNormals(mesh), *model, light, cfg.camera);
    if (!writeBmp(image, cfg.output.imageFile))
        return fail("Не удалось записать " + cfg.output.imageFile);
    std::cout << "Изображение (модель " << model->name() << "): " << cfg.output.imageFile
              << "\n";

    // 7. Окно OpenGL для проверки оболочки
    if (!cfg.showWindow) return 0;
    MeshRenderer sourceView, fileView;
    sourceView.setMesh(mesh);
    if (fileRead) fileView.setMesh(fromFile);
    std::cout << "ЛКМ - вращение, ПКМ и колесо - масштаб, W - каркас, T - вид сверху, "
                 "O - проекция, M - карта/файл\n";
    Viewer::run(argc, argv, sourceView, fileView.empty() ? nullptr : &fileView);
    return 0;
}

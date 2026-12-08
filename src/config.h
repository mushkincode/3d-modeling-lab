// Модуль конфигурации: параметры программы из файла JSON
#pragma once
#include <string>
#include "vec3.h"

struct InputConfig {
    std::string fileName;  // карта глубины .dat
};

struct OutputConfig {
    std::string fileName;   // файл оболочки
    std::string format;     // amf, ply, stl, obj
    std::string imageFile;  // изображение .bmp
};

struct ReflectionConfig {
    std::string type = "lambert";     // lambert, blinn_phong, oren_nayar
    Vec3 color{0.8, 0.8, 0.8};        // цвет поверхности (диффузное отражение)
    double ka = 0.15;                 // коэффициент фонового освещения
    double kd = 0.85;                 // коэффициент диффузного отражения
    double ks = 0.4;                  // коэффициент зеркального отражения (Фонг-Блинн)
    double shininess = 32;            // показатель блеска (Фонг-Блинн)
    double roughness = 0.3;           // шероховатость sigma, рад (Орен-Найар)
    Vec3 specularColor{1, 1, 1};      // цвет блика (Фонг-Блинн)
};

struct LightConfig {
    Vec3 direction{0, 0, 1};    // направление L на источник света
    Vec3 color{1, 1, 1};        // цвет источника
    double intensity = 1;       // интенсивность источника
    Vec3 ambient{1, 1, 1};      // цвет фонового освещения
};

struct CameraConfig {
    Vec3 position{0, 0, 1000};  // точка наблюдения
    Vec3 target{0, 0, 0};       // точка, в которую направлен взгляд
    Vec3 up{0, 1, 0};           // направление «вверх» на изображении
    bool orthographic = false;  // тип проецирования
    double fov = 40;            // угол обзора по вертикали, градусов (перспектива)
    double viewHeight = 300;    // высота видимой области (ортогональная проекция)
    int width = 1024, height = 768;  // размер изображения, пикселей
    Vec3 background{0.12, 0.13, 0.15};
};

struct Config {
    InputConfig input;
    OutputConfig output;
    ReflectionConfig reflection;
    LightConfig light;
    CameraConfig camera;
    bool showWindow = true;  // открыть окно OpenGL для проверки оболочки
};

// Чтение конфигурации. Пути к файлам задаются относительно файла конфигурации.
// При ошибке возвращает false и описание в error
bool loadConfig(const std::string& path, Config& config, std::string& error);

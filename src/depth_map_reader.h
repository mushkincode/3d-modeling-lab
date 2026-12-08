// Модуль чтения карты глубины: интерфейс и реализация для файла .dat
#pragma once
#include <memory>
#include <string>
#include "depth_map.h"

class IDepthMapReader {
public:
    virtual ~IDepthMapReader() = default;
    virtual bool read(const std::string& path, DepthMap& map) const = 0;
};

// .dat: double Height, double Width, затем Height*Width значений double
class DatDepthMapReader : public IDepthMapReader {
public:
    bool read(const std::string& path, DepthMap& map) const override;
};

// Выбор реализации по расширению файла (nullptr - формат не поддерживается)
std::unique_ptr<IDepthMapReader> createDepthMapReader(const std::string& path);

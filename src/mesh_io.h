// Модуль файлов оболочки: запись (экспорт) и чтение для сравнения
#pragma once
#include <memory>
#include <string>
#include "mesh.h"

class IMeshWriter {
public:
    virtual ~IMeshWriter() = default;
    virtual bool write(const Mesh& mesh, const std::string& path,
                       const std::string& name) const = 0;
};

class IMeshReader {
public:
    virtual ~IMeshReader() = default;
    virtual bool read(const std::string& path, Mesh& mesh) const = 0;
};

class AmfWriter : public IMeshWriter {  // AMF (XML), вариант 4
public:
    bool write(const Mesh& mesh, const std::string& path,
               const std::string& name) const override;
};

class PlyWriter : public IMeshWriter {  // PLY (текстовый) - пример расширения
public:
    bool write(const Mesh& mesh, const std::string& path,
               const std::string& name) const override;
};

class AmfReader : public IMeshReader {
public:
    bool read(const std::string& path, Mesh& mesh) const override;
};

// Выбор реализации по расширению файла
std::unique_ptr<IMeshWriter> createMeshWriter(const std::string& path);
std::unique_ptr<IMeshReader> createMeshReader(const std::string& path);

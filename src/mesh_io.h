// Модуль файлов оболочки: запись (экспорт) и чтение для сравнения.
// Форматы: AMF (XML), PLY, STL, OBJ (ASCII).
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

class AmfWriter : public IMeshWriter {
public:
    bool write(const Mesh& mesh, const std::string& path,
               const std::string& name) const override;
};

class PlyWriter : public IMeshWriter {
public:
    bool write(const Mesh& mesh, const std::string& path,
               const std::string& name) const override;
};

class StlWriter : public IMeshWriter {
public:
    bool write(const Mesh& mesh, const std::string& path,
               const std::string& name) const override;
};

class ObjWriter : public IMeshWriter {
public:
    bool write(const Mesh& mesh, const std::string& path,
               const std::string& name) const override;
};

class AmfReader : public IMeshReader {
public:
    bool read(const std::string& path, Mesh& mesh) const override;
};

class PlyReader : public IMeshReader {
public:
    bool read(const std::string& path, Mesh& mesh) const override;
};

class StlReader : public IMeshReader {
public:
    bool read(const std::string& path, Mesh& mesh) const override;
};

class ObjReader : public IMeshReader {
public:
    bool read(const std::string& path, Mesh& mesh) const override;
};

// Выбор реализации по названию формата: "amf", "ply", "stl", "obj"
// (nullptr - формат не поддерживается)
std::unique_ptr<IMeshWriter> createMeshWriter(const std::string& format);
std::unique_ptr<IMeshReader> createMeshReader(const std::string& format);

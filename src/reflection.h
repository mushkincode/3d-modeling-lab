// Модуль моделей отражения света поверхностью: Ламберт, Фонг-Блинн, Орен-Найар
#pragma once
#include <memory>
#include <string>
#include "config.h"
#include "vec3.h"

// Параллельные лучи одинаковой интенсивности
struct Light {
    Vec3 direction;  // единичный вектор L на источник света
    Vec3 radiance;   // цвет источника, умноженный на интенсивность
    Vec3 ambient;    // фоновое освещение
};

class IReflectionModel {
public:
    virtual ~IReflectionModel() = default;
    virtual std::string name() const = 0;
    // Цвет точки поверхности: n - нормаль, v - направление на наблюдателя
    // (единичные векторы, n обращена к наблюдателю)
    virtual Vec3 shade(Vec3 n, Vec3 v, const Light& light) const = 0;
};

// I = ka*Ia*C + kd*E*C*max(0, N·L)
class LambertModel : public IReflectionModel {
public:
    explicit LambertModel(const ReflectionConfig& p) : p_(p) {}
    std::string name() const override { return "Ламберта"; }
    Vec3 shade(Vec3 n, Vec3 v, const Light& light) const override;

private:
    ReflectionConfig p_;
};

// Ламберт + ks*E*Cs*max(0, N·H)^shininess, H = (L + V) / |L + V|
class BlinnPhongModel : public IReflectionModel {
public:
    explicit BlinnPhongModel(const ReflectionConfig& p) : p_(p) {}
    std::string name() const override { return "Фонга-Блинна"; }
    Vec3 shade(Vec3 n, Vec3 v, const Light& light) const override;

private:
    ReflectionConfig p_;
};

// kd*E*C*cos(ti)*(A + B*max(0, cos(fi_i - fi_r))*sin(alpha)*tan(beta)),
// A = 1 - 0.5*s^2/(s^2 + 0.33), B = 0.45*s^2/(s^2 + 0.09), s - шероховатость
class OrenNayarModel : public IReflectionModel {
public:
    explicit OrenNayarModel(const ReflectionConfig& p);
    std::string name() const override { return "Орена-Найара"; }
    Vec3 shade(Vec3 n, Vec3 v, const Light& light) const override;

private:
    ReflectionConfig p_;
    double a_, b_;  // коэффициенты A и B, зависят только от шероховатости
};

// Выбор модели по полю type: "lambert", "blinn_phong", "oren_nayar"
// (nullptr - модель не поддерживается)
std::unique_ptr<IReflectionModel> createReflectionModel(const ReflectionConfig& config);

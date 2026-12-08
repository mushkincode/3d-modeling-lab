#include "reflection.h"
#include <algorithm>
#include <cmath>

// фоновая составляющая, общая для всех моделей: ka * Ia * C
static Vec3 ambientTerm(const ReflectionConfig& p, const Light& light) {
    return mul(light.ambient, p.color) * p.ka;
}

Vec3 LambertModel::shade(Vec3 n, Vec3, const Light& light) const {
    const double nl = std::max(0.0, dot(n, light.direction));
    return ambientTerm(p_, light) + mul(light.radiance, p_.color) * (p_.kd * nl);
}

Vec3 BlinnPhongModel::shade(Vec3 n, Vec3 v, const Light& light) const {
    const double nl = std::max(0.0, dot(n, light.direction));
    Vec3 color = ambientTerm(p_, light) + mul(light.radiance, p_.color) * (p_.kd * nl);
    if (nl > 0) {  // блик только на освещённой стороне
        const Vec3 h = normalize(light.direction + v);
        const double spec = std::pow(std::max(0.0, dot(n, h)), p_.shininess);
        color = color + mul(light.radiance, p_.specularColor) * (p_.ks * spec);
    }
    return color;
}

OrenNayarModel::OrenNayarModel(const ReflectionConfig& p) : p_(p) {
    const double s2 = p.roughness * p.roughness;
    a_ = 1.0 - 0.5 * s2 / (s2 + 0.33);
    b_ = 0.45 * s2 / (s2 + 0.09);
}

Vec3 OrenNayarModel::shade(Vec3 n, Vec3 v, const Light& light) const {
    const Vec3 l = light.direction;
    const double nl = dot(n, l), nv = std::max(0.0, dot(n, v));
    Vec3 color = ambientTerm(p_, light);
    if (nl <= 0) return color;
    const double ti = std::acos(std::min(1.0, nl)), tr = std::acos(std::min(1.0, nv));
    const double alpha = std::max(ti, tr), beta = std::min(ti, tr);
    // cos(fi_i - fi_r): угол между проекциями L и V на касательную плоскость
    const Vec3 lp = l - n * nl, vp = v - n * nv;
    const double lpl = length(lp), vpl = length(vp);
    const double cosPhi = (lpl > 1e-9 && vpl > 1e-9) ? dot(lp, vp) / (lpl * vpl) : 0.0;
    const double k = a_ + b_ * std::max(0.0, cosPhi) * std::sin(alpha) * std::tan(beta);
    return color + mul(light.radiance, p_.color) * (p_.kd * nl * k);
}

std::unique_ptr<IReflectionModel> createReflectionModel(const ReflectionConfig& config) {
    if (config.type == "lambert") return std::make_unique<LambertModel>(config);
    if (config.type == "blinn_phong") return std::make_unique<BlinnPhongModel>(config);
    if (config.type == "oren_nayar") return std::make_unique<OrenNayarModel>(config);
    return nullptr;
}

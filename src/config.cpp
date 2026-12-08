#include "config.h"
#include <fstream>
#include <sstream>
#include "json.h"
#include "path_util.h"

// вектор из массива [x, y, z]; при другом значении - def
static Vec3 asVec3(const JsonValue& v, Vec3 def) {
    if (v.type != JsonValue::Type::Array || v.items.size() != 3) return def;
    return {v.items[0].asNumber(def.x), v.items[1].asNumber(def.y),
            v.items[2].asNumber(def.z)};
}

bool loadConfig(const std::string& path, Config& c, std::string& error) {
    std::ifstream in(path);
    if (!in) {
        error = "нет файла конфигурации " + path;
        return false;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    JsonValue root;
    if (!parseJson(ss.str(), root, error)) return false;

    const JsonValue& input = root["input"];
    c.input.fileName = input["file_name"].asString("");
    if (c.input.fileName.empty()) {
        error = "не задан input.file_name";
        return false;
    }
    c.input.fileName = resolvePath(path, c.input.fileName);

    const JsonValue& output = root["output"];
    const std::string stem = fileStem(c.input.fileName);
    c.output.format = output["format"].asString("amf");
    c.output.fileName =
        resolvePath(path, output["file_name"].asString(stem + "." + c.output.format));
    c.output.imageFile = resolvePath(path, output["image_file"].asString(stem + ".bmp"));

    const JsonValue& model = root["reflection_model"];
    ReflectionConfig& r = c.reflection;
    r.type = model["type"].asString(r.type);
    r.color = asVec3(model["color"], r.color);
    r.ka = model["ka"].asNumber(r.ka);
    r.kd = model["kd"].asNumber(r.kd);
    r.ks = model["ks"].asNumber(r.ks);
    r.shininess = model["shininess"].asNumber(r.shininess);
    r.roughness = model["roughness"].asNumber(r.roughness);
    r.specularColor = asVec3(model["specular_color"], r.specularColor);

    const JsonValue& light = root["light"];
    c.light.direction = asVec3(light["direction"], c.light.direction);
    c.light.color = asVec3(light["color"], c.light.color);
    c.light.intensity = light["intensity"].asNumber(c.light.intensity);
    c.light.ambient = asVec3(light["ambient"], c.light.ambient);

    const JsonValue& camera = root["camera"];
    CameraConfig& cam = c.camera;
    cam.position = asVec3(camera["position"], cam.position);
    cam.target = asVec3(camera["target"], cam.target);
    cam.up = asVec3(camera["up"], cam.up);
    cam.orthographic = camera["projection"].asString("perspective") == "orthographic";
    cam.fov = camera["fov"].asNumber(cam.fov);
    cam.viewHeight = camera["view_height"].asNumber(cam.viewHeight);
    cam.width = (int)camera["width"].asNumber(cam.width);
    cam.height = (int)camera["height"].asNumber(cam.height);
    cam.background = asVec3(camera["background"], cam.background);

    c.showWindow = root["show_window"].asBool(c.showWindow);

    if (cam.width < 16 || cam.height < 16 || cam.width > 8000 || cam.height > 8000) {
        error = "недопустимый размер изображения camera.width x camera.height";
        return false;
    }
    if (length(c.light.direction) < 1e-9 || length(cam.position - cam.target) < 1e-9) {
        error = "нулевое направление света или камеры";
        return false;
    }
    return true;
}

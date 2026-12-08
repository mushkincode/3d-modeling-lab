// Модуль разбора JSON: значение JSON и чтение текста в дерево значений
#pragma once
#include <map>
#include <string>
#include <vector>

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type = Type::Null;
    bool boolean = false;
    double number = 0;
    std::string text;
    std::vector<JsonValue> items;              // элементы массива
    std::map<std::string, JsonValue> fields;   // поля объекта

    // поле объекта; для отсутствующего поля - пустое значение (Null)
    const JsonValue& operator[](const std::string& key) const;

    // значения с проверкой типа: при другом типе возвращается def
    double asNumber(double def) const { return type == Type::Number ? number : def; }
    bool asBool(bool def) const { return type == Type::Bool ? boolean : def; }
    std::string asString(const std::string& def) const {
        return type == Type::String ? text : def;
    }
};

// Разбор текста JSON. При ошибке возвращает false и описание в error
bool parseJson(const std::string& text, JsonValue& value, std::string& error);

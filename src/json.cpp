#include "json.h"
#include <cctype>
#include <cstdlib>

const JsonValue& JsonValue::operator[](const std::string& key) const {
    static const JsonValue empty;
    auto it = fields.find(key);
    return it == fields.end() ? empty : it->second;
}

namespace {
// Рекурсивный разбор: каждая функция читает одно значение, начиная с позиции pos
class Parser {
public:
    explicit Parser(const std::string& s) : s_(s) {}

    bool parse(JsonValue& v, std::string& error) {
        if (!value(v) || (skipSpaces(), pos_ != s_.size())) {
            error = "ошибка JSON в позиции " + std::to_string(pos_);
            return false;
        }
        return true;
    }

private:
    void skipSpaces() {
        while (pos_ < s_.size() && std::isspace((unsigned char)s_[pos_])) ++pos_;
    }
    bool consume(char c) {
        skipSpaces();
        if (pos_ < s_.size() && s_[pos_] == c) {
            ++pos_;
            return true;
        }
        return false;
    }
    bool word(const char* w) {
        const std::string str(w);
        if (s_.compare(pos_, str.size(), str) != 0) return false;
        pos_ += str.size();
        return true;
    }

    bool value(JsonValue& v) {
        skipSpaces();
        if (pos_ >= s_.size()) return false;
        const char c = s_[pos_];
        if (c == '{') return object(v);
        if (c == '[') return array(v);
        if (c == '"') {
            v.type = JsonValue::Type::String;
            return string(v.text);
        }
        if (word("true") || word("false")) {
            v.type = JsonValue::Type::Bool;
            v.boolean = (c == 't');
            return true;
        }
        if (word("null")) return true;
        return number(v);
    }

    bool number(JsonValue& v) {
        const char* start = s_.c_str() + pos_;
        char* end = nullptr;
        v.number = std::strtod(start, &end);
        if (end == start) return false;
        v.type = JsonValue::Type::Number;
        pos_ += end - start;
        return true;
    }

    bool string(std::string& out) {
        ++pos_;  // открывающая кавычка
        while (pos_ < s_.size() && s_[pos_] != '"') {
            char c = s_[pos_++];
            if (c == '\\' && pos_ < s_.size()) {
                c = s_[pos_++];
                if (c == 'n')
                    c = '\n';
                else if (c == 't')
                    c = '\t';
                else if (c == 'u') {  // \uXXXX: символ записывается в UTF-8
                    const unsigned code =
                        std::strtoul(s_.substr(pos_, 4).c_str(), nullptr, 16);
                    pos_ += 4;
                    if (code < 0x80)
                        out += (char)code;
                    else if (code < 0x800) {
                        out += (char)(0xC0 | code >> 6);
                        out += (char)(0x80 | (code & 0x3F));
                    } else {
                        out += (char)(0xE0 | code >> 12);
                        out += (char)(0x80 | (code >> 6 & 0x3F));
                        out += (char)(0x80 | (code & 0x3F));
                    }
                    continue;
                }
            }
            out += c;
        }
        return pos_ < s_.size() && s_[pos_++] == '"';
    }

    bool array(JsonValue& v) {
        v.type = JsonValue::Type::Array;
        ++pos_;
        if (consume(']')) return true;
        do {
            v.items.emplace_back();
            if (!value(v.items.back())) return false;
        } while (consume(','));
        return consume(']');
    }

    bool object(JsonValue& v) {
        v.type = JsonValue::Type::Object;
        ++pos_;
        if (consume('}')) return true;
        do {
            std::string key;
            skipSpaces();
            if (pos_ >= s_.size() || s_[pos_] != '"' || !string(key) || !consume(':'))
                return false;
            if (!value(v.fields[key])) return false;
        } while (consume(','));
        return consume('}');
    }

    const std::string& s_;
    size_t pos_ = 0;
};
}  // namespace

bool parseJson(const std::string& text, JsonValue& value, std::string& error) {
    value = JsonValue();
    return Parser(text).parse(value, error);
}

#include "Json.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>


JsonValue JsonValue::Object() {
    JsonValue v;
    v.type = Type::Object;
    return v;
}

JsonValue JsonValue::Array() {
    JsonValue v;
    v.type = Type::Array;
    return v;
}

JsonValue JsonValue::UUID(uint64_t value) {
    return JsonValue(std::to_string(value));
}

JsonValue JsonValue::Vec3(float x, float y, float z) {
    JsonValue v = Array();
    v.Push(x); v.Push(y); v.Push(z);
    return v;
}

JsonValue JsonValue::Vec4(float x, float y, float z, float w) {
    JsonValue v = Array();
    v.Push(x); v.Push(y); v.Push(z); v.Push(w);
    return v;
}


bool JsonValue::AsBool(bool fallback) const {
    return type == Type::Bool ? boolValue : fallback;
}

float JsonValue::AsFloat(float fallback) const {
    return type == Type::Number ? (float)numberValue : fallback;
}

int JsonValue::AsInt(int fallback) const {
    return type == Type::Number ? (int)numberValue : fallback;
}

std::string JsonValue::AsString(const std::string& fallback) const {
    return type == Type::String ? stringValue : fallback;
}

uint64_t JsonValue::AsUUID() const {
    if (type != Type::String || stringValue.empty()) return 0;
    for (char c : stringValue) if (c < '0' || c > '9') return 0;
    return std::strtoull(stringValue.c_str(), nullptr, 10);
}

bool JsonValue::AsFloats(float* out, size_t count) const {
    if (type != Type::Array || arrayValue.size() != count) return false;
    for (size_t i = 0; i < count; ++i) {
        if (arrayValue[i].type != Type::Number) return false;
        out[i] = (float)arrayValue[i].numberValue;
    }
    return true;
}


void JsonValue::Push(const JsonValue& value) {
    if (type != Type::Array) { *this = Array(); }
    arrayValue.push_back(value);
}

size_t JsonValue::Size() const {
    return type == Type::Array ? arrayValue.size() : 0;
}

static const JsonValue& NullValue() {
    static const JsonValue null;
    return null;
}

const JsonValue& JsonValue::operator[](size_t index) const {
    return (type == Type::Array && index < arrayValue.size()) ? arrayValue[index] : NullValue();
}

void JsonValue::Set(const std::string& key, const JsonValue& value) {
    if (type != Type::Object) { *this = Object(); }
    for (auto& entry : objectValue) {
        if (entry.first == key) { entry.second = value; return; }
    }
    objectValue.emplace_back(key, value);
}

bool JsonValue::Has(const std::string& key) const {
    if (type != Type::Object) return false;
    for (const auto& entry : objectValue) if (entry.first == key) return true;
    return false;
}

const JsonValue& JsonValue::Get(const std::string& key) const {
    if (type == Type::Object) {
        for (const auto& entry : objectValue) if (entry.first == key) return entry.second;
    }
    return NullValue();
}


static void WriteEscaped(std::string& out, const std::string& s) {
    out += '"';
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                char buf[8];
                std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                out += buf;
            }
            else out += (char)c;
        }
    }
    out += '"';
}

static void NewLine(std::string& out, bool pretty, int indent) {
    if (!pretty) return;
    out += '\n';
    out.append((size_t)indent * 2, ' ');
}

static bool IsFlatNumberArray(const std::vector<JsonValue>& values) {
    for (const JsonValue& v : values) if (v.GetType() != JsonValue::Type::Number) return false;
    return true;
}

void JsonValue::DumpTo(std::string& out, bool pretty, int indent) const {
    switch (type) {
    case Type::Null:   out += "null"; break;
    case Type::Bool:   out += boolValue ? "true" : "false"; break;
    case Type::String: WriteEscaped(out, stringValue); break;

    case Type::Number: {
        if (!std::isfinite(numberValue)) { out += "0"; break; }   
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.9g", numberValue);   
        out += buf;
        break;
    }

    case Type::Array: {
        if (arrayValue.empty()) { out += "[]"; break; }
        const bool inlineArray = IsFlatNumberArray(arrayValue);
        out += '[';
        for (size_t i = 0; i < arrayValue.size(); ++i) {
            if (i > 0) out += inlineArray && pretty ? ", " : ",";
            if (!inlineArray) NewLine(out, pretty, indent + 1);
            arrayValue[i].DumpTo(out, pretty, indent + 1);
        }
        if (!inlineArray) NewLine(out, pretty, indent);
        out += ']';
        break;
    }

    case Type::Object: {
        if (objectValue.empty()) { out += "{}"; break; }
        out += '{';
        for (size_t i = 0; i < objectValue.size(); ++i) {
            if (i > 0) out += ',';
            NewLine(out, pretty, indent + 1);
            WriteEscaped(out, objectValue[i].first);
            out += pretty ? ": " : ":";
            objectValue[i].second.DumpTo(out, pretty, indent + 1);
        }
        NewLine(out, pretty, indent);
        out += '}';
        break;
    }
    }
}

std::string JsonValue::Dump(bool pretty) const {
    std::string out;
    DumpTo(out, pretty, 0);
    if (pretty) out += '\n';
    return out;
}


namespace {
    struct Parser {
        const std::string& text;
        size_t pos = 0;
        std::string error;
        int depth = 0;

        explicit Parser(const std::string& t) : text(t) {}

        bool Fail(const char* msg) {
            if (error.empty()) error = std::string(msg) + " (posicion " + std::to_string(pos) + ")";
            return false;
        }

        void SkipSpaces() {
            while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\n' || text[pos] == '\r')) ++pos;
        }

        bool Match(const char* word) {
            size_t i = 0;
            while (word[i] != '\0') {
                if (pos + i >= text.size() || text[pos + i] != word[i]) return false;
                ++i;
            }
            pos += i;
            return true;
        }

        static void AppendUTF8(std::string& out, unsigned int cp) {
            if (cp < 0x80) out += (char)cp;
            else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
            else if (cp < 0x10000) { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
            else { out += (char)(0xF0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 0x3F)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
        }

        bool ParseHex4(unsigned int& out) {
            if (pos + 4 > text.size()) return Fail("\\u incompleto");
            out = 0;
            for (int i = 0; i < 4; ++i) {
                const char c = text[pos++];
                out <<= 4;
                if (c >= '0' && c <= '9') out |= (unsigned)(c - '0');
                else if (c >= 'a' && c <= 'f') out |= (unsigned)(c - 'a' + 10);
                else if (c >= 'A' && c <= 'F') out |= (unsigned)(c - 'A' + 10);
                else return Fail("\\u con caracteres no hexadecimales");
            }
            return true;
        }

        bool ParseString(std::string& out) {
            ++pos;  
            while (pos < text.size()) {
                const char c = text[pos++];
                if (c == '"') return true;
                if (c != '\\') { out += c; continue; }

                if (pos >= text.size()) break;
                const char e = text[pos++];
                switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    unsigned int cp = 0;
                    if (!ParseHex4(cp)) return false;
                    if (cp >= 0xD800 && cp <= 0xDBFF && Match("\\u")) {
                        unsigned int low = 0;
                        if (!ParseHex4(low)) return false;
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                    }
                    AppendUTF8(out, cp);
                    break;
                }
                default: return Fail("secuencia de escape no valida");
                }
            }
            return Fail("texto sin cerrar");
        }

        bool ParseNumber(JsonValue& out) {
            const char* start = text.c_str() + pos;
            char* end = nullptr;
            const double value = std::strtod(start, &end);
            if (end == start) return Fail("numero no valido");
            pos += (size_t)(end - start);
            out = JsonValue(value);
            return true;
        }

        bool ParseValue(JsonValue& out) {
            if (++depth > 256) return Fail("anidamiento demasiado profundo");
            SkipSpaces();
            if (pos >= text.size()) return Fail("se esperaba un valor");

            bool ok = true;
            const char c = text[pos];
            if (c == '{') ok = ParseObject(out);
            else if (c == '[') ok = ParseArray(out);
            else if (c == '"') { std::string s; ok = ParseString(s); out = JsonValue(s); }
            else if (c == '-' || (c >= '0' && c <= '9')) ok = ParseNumber(out);
            else if (Match("true")) out = JsonValue(true);
            else if (Match("false")) out = JsonValue(false);
            else if (Match("null")) out = JsonValue();
            else ok = Fail("caracter inesperado");

            --depth;
            return ok;
        }

        bool ParseArray(JsonValue& out) {
            ++pos;   // '['
            out = JsonValue::Array();
            SkipSpaces();
            if (pos < text.size() && text[pos] == ']') { ++pos; return true; }

            while (true) {
                JsonValue element;
                if (!ParseValue(element)) return false;
                out.Push(element);

                SkipSpaces();
                if (pos >= text.size()) return Fail("array sin cerrar");
                if (text[pos] == ',') { ++pos; continue; }
                if (text[pos] == ']') { ++pos; return true; }
                return Fail("se esperaba ',' o ']'");
            }
        }

        bool ParseObject(JsonValue& out) {
            ++pos;   // '{'
            out = JsonValue::Object();
            SkipSpaces();
            if (pos < text.size() && text[pos] == '}') { ++pos; return true; }

            while (true) {
                SkipSpaces();
                if (pos >= text.size() || text[pos] != '"') return Fail("se esperaba el nombre de un campo");
                std::string key;
                if (!ParseString(key)) return false;

                SkipSpaces();
                if (pos >= text.size() || text[pos] != ':') return Fail("se esperaba ':'");
                ++pos;

                JsonValue value;
                if (!ParseValue(value)) return false;
                out.Set(key, value);

                SkipSpaces();
                if (pos >= text.size()) return Fail("objeto sin cerrar");
                if (text[pos] == ',') { ++pos; continue; }
                if (text[pos] == '}') { ++pos; return true; }
                return Fail("se esperaba ',' o '}'");
            }
        }
    };
}

bool JsonValue::Parse(const std::string& text, JsonValue& out, std::string* error) {
    Parser parser(text);
    JsonValue result;
    bool ok = parser.ParseValue(result);
    if (ok) {
        parser.SkipSpaces();
        if (parser.pos != text.size()) ok = parser.Fail("texto sobrante despues del JSON");
    }

    if (!ok) {
        if (error) *error = parser.error;
        return false;
    }
    out = std::move(result);
    return true;
}

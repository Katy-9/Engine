#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    JsonValue() = default;
    JsonValue(bool value) : type(Type::Bool), boolValue(value) {}
    JsonValue(int value) : type(Type::Number), numberValue(value) {}
    JsonValue(float value) : type(Type::Number), numberValue(value) {}
    JsonValue(double value) : type(Type::Number), numberValue(value) {}
    JsonValue(const char* value) : type(Type::String), stringValue(value ? value : "") {}
    JsonValue(const std::string& value) : type(Type::String), stringValue(value) {}

    static JsonValue Object();
    static JsonValue Array();
    static JsonValue UUID(uint64_t value);                  
    static JsonValue Vec3(float x, float y, float z);       
    static JsonValue Vec4(float x, float y, float z, float w);

    Type GetType() const { return type; }
    bool IsNull() const { return type == Type::Null; }
    bool IsObject() const { return type == Type::Object; }
    bool IsArray() const { return type == Type::Array; }

    bool AsBool(bool fallback = false) const;
    float AsFloat(float fallback = 0.0f) const;
    int AsInt(int fallback = 0) const;
    std::string AsString(const std::string& fallback = "") const;
    uint64_t AsUUID() const;                                
    bool AsFloats(float* out, size_t count) const;

    void Push(const JsonValue& value);
    size_t Size() const;                                      
    const JsonValue& operator[](size_t index) const;         

  
    void Set(const std::string& key, const JsonValue& value);
    bool Has(const std::string& key) const;
    const JsonValue& Get(const std::string& key) const;       
    std::string Dump(bool pretty = true) const;

    static bool Parse(const std::string& text, JsonValue& out, std::string* error = nullptr);

private:
    void DumpTo(std::string& out, bool pretty, int indent) const;

    Type type = Type::Null;
    bool boolValue = false;
    double numberValue = 0.0;
    std::string stringValue;
    std::vector<JsonValue> arrayValue;
    std::vector<std::pair<std::string, JsonValue>> objectValue;
};

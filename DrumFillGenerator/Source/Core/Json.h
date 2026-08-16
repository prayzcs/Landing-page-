/*
  ==============================================================================

    Json.h
    A very small JSON value type + parser/serialiser.

    Presets, the fill library and the plugin state are all stored as JSON.
    Keeping the implementation inside the core (instead of using JUCE's var)
    means the whole preset system can be exercised from the headless tests.

  ==============================================================================
*/

#pragma once

#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace dfg
{

class JsonValue
{
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    JsonValue() = default;
    JsonValue (bool b)          : type (Type::Bool),   boolValue (b) {}
    JsonValue (double d)        : type (Type::Number), numberValue (d) {}
    JsonValue (int i)           : type (Type::Number), numberValue (static_cast<double> (i)) {}
    JsonValue (const char* s)   : type (Type::String), stringValue (s ? s : "") {}
    JsonValue (std::string s)   : type (Type::String), stringValue (std::move (s)) {}

    static JsonValue object() { JsonValue v; v.type = Type::Object; return v; }
    static JsonValue array()  { JsonValue v; v.type = Type::Array;  return v; }

    Type getType() const noexcept { return type; }
    bool isNull()   const noexcept { return type == Type::Null; }
    bool isObject() const noexcept { return type == Type::Object; }
    bool isArray()  const noexcept { return type == Type::Array; }
    bool isNumber() const noexcept { return type == Type::Number; }
    bool isString() const noexcept { return type == Type::String; }
    bool isBool()   const noexcept { return type == Type::Bool; }

    //==========================================================================
    // Object access
    void set (const std::string& key, JsonValue value)
    {
        type = Type::Object;

        for (auto& pair : members)
        {
            if (pair.first == key)
            {
                pair.second = std::move (value);
                return;
            }
        }

        members.emplace_back (key, std::move (value));
    }

    bool has (const std::string& key) const
    {
        for (const auto& pair : members)
            if (pair.first == key)
                return true;

        return false;
    }

    const JsonValue& operator[] (const std::string& key) const
    {
        static const JsonValue nullValue;

        for (const auto& pair : members)
            if (pair.first == key)
                return pair.second;

        return nullValue;
    }

    const std::vector<std::pair<std::string, JsonValue>>& getMembers() const noexcept { return members; }

    //==========================================================================
    // Array access
    void append (JsonValue value)
    {
        type = Type::Array;
        elements.push_back (std::move (value));
    }

    size_t size() const noexcept { return type == Type::Array ? elements.size() : 0; }

    const JsonValue& at (size_t index) const
    {
        static const JsonValue nullValue;
        return index < elements.size() ? elements[index] : nullValue;
    }

    const std::vector<JsonValue>& getElements() const noexcept { return elements; }

    //==========================================================================
    // Typed getters with defaults
    double      asDouble (double def = 0.0) const { return type == Type::Number ? numberValue : def; }
    float       asFloat  (float def = 0.0f) const { return type == Type::Number ? static_cast<float> (numberValue) : def; }
    int         asInt    (int def = 0)      const { return type == Type::Number ? static_cast<int> (std::lround (numberValue)) : def; }
    bool        asBool   (bool def = false) const { return type == Type::Bool ? boolValue : (type == Type::Number ? numberValue != 0.0 : def); }
    std::string asString (const std::string& def = {}) const { return type == Type::String ? stringValue : def; }

    //==========================================================================
    /** Serialises to text. `indent >= 0` pretty-prints. */
    std::string toString (int indent = -1) const;

    /** Parses text. Returns a Null value on malformed input. */
    static JsonValue parse (const std::string& text);

private:
    void write (std::string& out, int indent, int depth) const;

    Type type = Type::Null;
    bool boolValue = false;
    double numberValue = 0.0;
    std::string stringValue;
    std::vector<JsonValue> elements;
    std::vector<std::pair<std::string, JsonValue>> members;
};

} // namespace dfg

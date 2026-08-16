/*
  ==============================================================================

    Json.cpp

  ==============================================================================
*/

#include "Json.h"

#include <cstdio>
#include <cstdlib>

namespace dfg
{

namespace
{
    void escapeInto (std::string& out, const std::string& s)
    {
        out += '"';

        for (char c : s)
        {
            switch (c)
            {
                case '"':  out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n";  break;
                case '\r': out += "\\r";  break;
                case '\t': out += "\\t";  break;
                case '\b': out += "\\b";  break;
                case '\f': out += "\\f";  break;
                default:
                    if (static_cast<unsigned char> (c) < 0x20)
                    {
                        char buf[8];
                        std::snprintf (buf, sizeof (buf), "\\u%04x", static_cast<unsigned> (c) & 0xFF);
                        out += buf;
                    }
                    else
                    {
                        out += c;
                    }
                    break;
            }
        }

        out += '"';
    }

    std::string numberToString (double v)
    {
        if (v == std::floor (v) && std::fabs (v) < 1.0e15)
        {
            char buf[32];
            std::snprintf (buf, sizeof (buf), "%lld", static_cast<long long> (v));
            return buf;
        }

        char buf[40];
        std::snprintf (buf, sizeof (buf), "%.6g", v);
        return buf;
    }

    void newLine (std::string& out, int indent, int depth)
    {
        if (indent < 0)
            return;

        out += '\n';
        out.append (static_cast<size_t> (indent * depth), ' ');
    }

    //==========================================================================
    struct Parser
    {
        const std::string& text;
        size_t pos = 0;
        bool failed = false;

        explicit Parser (const std::string& t) : text (t) {}

        void skipWhitespace()
        {
            while (pos < text.size())
            {
                const char c = text[pos];

                if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
                    ++pos;
                else
                    break;
            }
        }

        bool match (char c)
        {
            skipWhitespace();

            if (pos < text.size() && text[pos] == c)
            {
                ++pos;
                return true;
            }

            return false;
        }

        bool matchLiteral (const char* literal)
        {
            skipWhitespace();
            const size_t len = std::string (literal).size();

            if (text.compare (pos, len, literal) == 0)
            {
                pos += len;
                return true;
            }

            return false;
        }

        std::string parseString()
        {
            std::string result;

            if (! match ('"'))
            {
                failed = true;
                return result;
            }

            while (pos < text.size())
            {
                const char c = text[pos++];

                if (c == '"')
                    return result;

                if (c != '\\')
                {
                    result += c;
                    continue;
                }

                if (pos >= text.size())
                    break;

                const char esc = text[pos++];

                switch (esc)
                {
                    case '"':  result += '"';  break;
                    case '\\': result += '\\'; break;
                    case '/':  result += '/';  break;
                    case 'n':  result += '\n'; break;
                    case 'r':  result += '\r'; break;
                    case 't':  result += '\t'; break;
                    case 'b':  result += '\b'; break;
                    case 'f':  result += '\f'; break;
                    case 'u':
                    {
                        if (pos + 4 > text.size())
                        {
                            failed = true;
                            return result;
                        }

                        const unsigned code = static_cast<unsigned> (
                            std::strtoul (text.substr (pos, 4).c_str(), nullptr, 16));
                        pos += 4;

                        // Minimal UTF-8 encoding (BMP only - enough for preset names).
                        if (code < 0x80)
                        {
                            result += static_cast<char> (code);
                        }
                        else if (code < 0x800)
                        {
                            result += static_cast<char> (0xC0 | (code >> 6));
                            result += static_cast<char> (0x80 | (code & 0x3F));
                        }
                        else
                        {
                            result += static_cast<char> (0xE0 | (code >> 12));
                            result += static_cast<char> (0x80 | ((code >> 6) & 0x3F));
                            result += static_cast<char> (0x80 | (code & 0x3F));
                        }
                        break;
                    }
                    default:
                        failed = true;
                        return result;
                }
            }

            failed = true;
            return result;
        }

        JsonValue parseValue()
        {
            skipWhitespace();

            if (pos >= text.size())
            {
                failed = true;
                return {};
            }

            const char c = text[pos];

            if (c == '{')
            {
                ++pos;
                JsonValue obj = JsonValue::object();
                skipWhitespace();

                if (match ('}'))
                    return obj;

                for (;;)
                {
                    skipWhitespace();
                    const std::string key = parseString();

                    if (failed || ! match (':'))
                    {
                        failed = true;
                        return {};
                    }

                    obj.set (key, parseValue());

                    if (failed)
                        return {};

                    if (match (','))
                        continue;

                    if (match ('}'))
                        return obj;

                    failed = true;
                    return {};
                }
            }

            if (c == '[')
            {
                ++pos;
                JsonValue arr = JsonValue::array();
                skipWhitespace();

                if (match (']'))
                    return arr;

                for (;;)
                {
                    arr.append (parseValue());

                    if (failed)
                        return {};

                    if (match (','))
                        continue;

                    if (match (']'))
                        return arr;

                    failed = true;
                    return {};
                }
            }

            if (c == '"')
                return JsonValue (parseString());

            if (matchLiteral ("true"))  return JsonValue (true);
            if (matchLiteral ("false")) return JsonValue (false);
            if (matchLiteral ("null"))  return {};

            // Number
            const size_t start = pos;

            if (pos < text.size() && (text[pos] == '-' || text[pos] == '+'))
                ++pos;

            bool anyDigits = false;

            while (pos < text.size())
            {
                const char d = text[pos];

                if ((d >= '0' && d <= '9'))
                {
                    anyDigits = true;
                    ++pos;
                }
                else if (d == '.' || d == 'e' || d == 'E' || d == '+' || d == '-')
                {
                    ++pos;
                }
                else
                {
                    break;
                }
            }

            if (! anyDigits)
            {
                failed = true;
                return {};
            }

            return JsonValue (std::strtod (text.substr (start, pos - start).c_str(), nullptr));
        }
    };
}

//==============================================================================
void JsonValue::write (std::string& out, int indent, int depth) const
{
    switch (type)
    {
        case Type::Null:   out += "null"; break;
        case Type::Bool:   out += boolValue ? "true" : "false"; break;
        case Type::Number: out += numberToString (numberValue); break;
        case Type::String: escapeInto (out, stringValue); break;

        case Type::Array:
        {
            if (elements.empty())
            {
                out += "[]";
                break;
            }

            out += '[';

            for (size_t i = 0; i < elements.size(); ++i)
            {
                if (i > 0)
                    out += ',';

                newLine (out, indent, depth + 1);
                elements[i].write (out, indent, depth + 1);
            }

            newLine (out, indent, depth);
            out += ']';
            break;
        }

        case Type::Object:
        {
            if (members.empty())
            {
                out += "{}";
                break;
            }

            out += '{';

            for (size_t i = 0; i < members.size(); ++i)
            {
                if (i > 0)
                    out += ',';

                newLine (out, indent, depth + 1);
                escapeInto (out, members[i].first);
                out += ':';

                if (indent >= 0)
                    out += ' ';

                members[i].second.write (out, indent, depth + 1);
            }

            newLine (out, indent, depth);
            out += '}';
            break;
        }
    }
}

std::string JsonValue::toString (int indent) const
{
    std::string out;
    out.reserve (256);
    write (out, indent, 0);
    return out;
}

JsonValue JsonValue::parse (const std::string& text)
{
    Parser parser (text);
    JsonValue result = parser.parseValue();

    if (parser.failed)
        return {};

    return result;
}

} // namespace dfg

#pragma once

#include "core/container/UnorderedMap.hpp"
#include "core/container/Vector.hpp"
#include "core/container/String.hpp"
#include <variant>

namespace slug::core
{

struct JsonValue
{
    using Object = core::TUnorderedMap<core::String, JsonValue>;
    using Array = core::TVector<JsonValue>;
    using Variant = std::variant<
        std::nullptr_t,
        bool,
        int64_t,
        double,
        core::String,
        Array,
        Object>;

    Variant value;

    JsonValue()
        : value(nullptr)
    {
    }

    JsonValue(std::nullptr_t)
        : value(nullptr)
    {
    }

    JsonValue(bool v)
        : value(v)
    {
    }

    JsonValue(int64_t v)
        : value(v)
    {
    }

    JsonValue(double v)
        : value(v)
    {
    }

    JsonValue(const core::String& v)
        : value(v)
    {
    }

    JsonValue(core::String&& v)
        : value(std::move(v))
    {
    }

    JsonValue(const char* v)
        : value(core::String(v))
    {
    }

    JsonValue(const Array& v)
        : value(v)
    {
    }

    JsonValue(Array&& v)
        : value(std::move(v))
    {
    }

    JsonValue(const Object& v) : value(v)
    {
    }

    JsonValue(Object&& v)
        : value(std::move(v))
    {
    }

    bool IsNull()   const
    {
        return std::holds_alternative<std::nullptr_t>(value);
    }

    bool IsBool()   const
    {
        return std::holds_alternative<bool>(value);
    }

    bool IsInteger()    const
    {
        return std::holds_alternative<std::int64_t>(value);
    }
    bool IsFloating() const
    {
        return std::holds_alternative<double>(value);
    }
    bool IsString() const
    {
        return std::holds_alternative<core::String>(value);
    }
    bool IsArray()  const
    {
        return std::holds_alternative<Array>(value);
    }
    bool IsObject() const
    {
        return std::holds_alternative<Object>(value);
    }

    bool& AsBool()
    {
        return std::get<bool>(value);
    }
    const bool& AsBool() const
    {
        return std::get<bool>(value);
    }

    int64_t& AsInteger()
    {
        return std::get<std::int64_t>(value);
    }
    const int64_t& AsInteger() const
    {
        return std::get<std::int64_t>(value);
    }

    double& AsFloating()
    {
        return std::get<double>(value);
    }
    const double& AsFloating() const
    {
        return std::get<double>(value);
    }

    core::String& AsString()
    {
        return std::get<core::String>(value);
    }

    const core::String& AsString() const
    {
        return std::get<core::String>(value);
    }

    Array& AsArray()
    {
        return std::get<Array>(value);
    }
    const Array& AsArray() const
    {
        return std::get<Array>(value);
    }

    Object& AsObject()
    {
        return std::get<Object>(value);
    }
    const Object& AsObject() const
    {
        return std::get<Object>(value);
    }

    static core::String EscapeString(const core::String& s)
    {
        core::String out;
        out.reserve(s.size());

        for (char c : s)
        {
            switch (c)
            {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20)
                {
                    out += core::StringUtility::Snprintf(
                        "\\u%04x", static_cast<unsigned int>(static_cast<unsigned char>(c)));
                }
                else
                {
                    out += c;
                }
                break;
            }
        }

        return out;
    }

    core::String ToString(int indentSpaces = 4, int depth = 0) const
    {
        const bool pretty = indentSpaces >= 0;

        if (IsNull())
        {
            return "null";
        }

        if (IsBool())
        {
            return AsBool() ? "true" : "false";
        }

        if (IsInteger())
        {
            return core::StringUtility::Snprintf("%lld", static_cast<long long>(AsInteger()));
        }

        if (IsFloating())
        {
            return core::StringUtility::Snprintf("%.17g", AsFloating());
        }

        if (IsString())
        {
            return "\"" + EscapeString(AsString()) + "\"";
        }

        if (IsArray())
        {
            if (AsArray().empty()) return "[]";

            core::String out = "[";
            bool first = true;
            for (const auto& e : AsArray())
            {
                if (!first) out += ",";
                first = false;
                if (pretty)
                {
                    out += "\n";
                    out.append(static_cast<size_t>(indentSpaces * (depth + 1)), ' ');
                }
                out += e.ToString(indentSpaces, depth + 1);
            }
            if (pretty)
            {
                out += "\n";
                out.append(static_cast<size_t>(indentSpaces * depth), ' ');
            }
            out += "]";
            return out;
        }

        // Object
        if (AsObject().empty()) return "{}";

        core::String out = "{";
        bool first = true;
        for (const auto& [k, v] : AsObject())
        {
            if (!first) out += ",";
            first = false;
            if (pretty)
            {
                out += "\n";
                out.append(static_cast<size_t>(indentSpaces * (depth + 1)), ' ');
            }
            out += "\"" + EscapeString(k) + "\":";
            if (pretty) out += " ";
            out += v.ToString(indentSpaces, depth + 1);
        }
        if (pretty)
        {
            out += "\n";
            out.append(static_cast<size_t>(indentSpaces * depth), ' ');
        }
        out += "}";
        return out;
    }
};

}

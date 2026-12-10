/* The editor's JSON (json.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include "json.h"

namespace hfjson
{
const Value* Value::Find(const std::string& name) const
{
    for (auto& m : members) if (m.first == name) return &m.second;
    return nullptr;
}
Value* Value::Find(const std::string& name)
{
    for (auto& m : members) if (m.first == name) return &m.second;
    return nullptr;
}
const Value* Value::Find(const std::string& name, Kind kind) const
{
    const Value* found = Find(name);
    return found != nullptr && found->kind == kind ? found : nullptr;
}
Value& Value::At(const std::string& name)
{
    if (Value* found = Find(name)) return *found;
    members.emplace_back(name, Value{});
    members.back().second.kind = Object;
    return members.back().second;
}
void Value::Erase(const std::string& name)
{
    for (size_t i = 0; i < members.size(); i++) if (members[i].first == name) { members.erase(members.begin() + (long)i); return; }
}
double Value::AsNumber(double fallback) const
{
    if (kind != Number) return fallback;
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    double number = 0;
    if (!(input >> std::noskipws >> number) || !input.eof() || !std::isfinite(number)) return fallback;
    return number;
}
std::string Value::GetString(const std::string& name, const std::string& fallback) const
{
    const Value* v = Find(name);
    return v != nullptr && v->kind == String ? v->text : fallback;
}
double Value::GetNumber(const std::string& name, double fallback) const
{
    const Value* v = Find(name);
    return v != nullptr ? v->AsNumber(fallback) : fallback;
}
bool Value::GetBool(const std::string& name, bool fallback) const
{
    const Value* v = Find(name);
    return v != nullptr && v->kind == Bool ? v->boolean : fallback;
}
Value Value::MakeNumber(double value, bool whole)
{
    Value v;
    if (!std::isfinite(value)) return v;
    v.kind = Number;
    std::ostringstream number;
    number.imbue(std::locale::classic());
    if (whole) number << std::fixed << std::setprecision(0);
    else number << std::setprecision(std::numeric_limits<double>::max_digits10);
    number << value;
    v.text = number.str();
    return v;
}
Value Value::MakeString(const std::string& text)
{
    Value v;
    v.kind = String;
    v.text = text;
    return v;
}
Value Value::MakeBool(bool value)
{
    Value v;
    v.kind = Bool;
    v.boolean = value;
    return v;
}

namespace
{
/* Encode a validated Unicode scalar in UTF-8. */
void AppendUtf8(std::string& out, unsigned code)
{
    if (code < 0x80) out += (char)code;
    else if (code < 0x800) { out += (char)(0xC0 | (code >> 6)); out += (char)(0x80 | (code & 0x3F)); }
    else if (code < 0x10000) { out += (char)(0xE0 | (code >> 12)); out += (char)(0x80 | ((code >> 6) & 0x3F)); out += (char)(0x80 | (code & 0x3F)); }
    else { out += (char)(0xF0 | (code >> 18)); out += (char)(0x80 | ((code >> 12) & 0x3F)); out += (char)(0x80 | ((code >> 6) & 0x3F)); out += (char)(0x80 | (code & 0x3F)); }
}

bool Digit(char c) { return c >= '0' && c <= '9'; }

struct Reader
{
    const char* at;
    const char* end;
    bool ok = true;

    void Space() { while (at < end && (*at == ' ' || *at == '\t' || *at == '\r' || *at == '\n')) at++; }
    bool Eat(char c) { Space(); if (at < end && *at == c) { at++; return true; } return false; }
    bool Hex4(unsigned& code)
    {
        if (end - at < 4) return false;
        code = 0;
        for (int i = 0; i < 4; ++i)
        {
            const char c = *at++;
            unsigned digit;
            if (Digit(c)) digit = (unsigned)(c - '0');
            else if (c >= 'a' && c <= 'f') digit = (unsigned)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') digit = (unsigned)(c - 'A' + 10);
            else return false;
            code = (code << 4) | digit;
        }
        return true;
    }
    void Escape(std::string& out)
    {
        if (at == end) { ok = false; return; }
        switch (*at++)
        {
        case '"': out += '"'; return;
        case '\\': out += '\\'; return;
        case '/': out += '/'; return;
        case 'n': out += '\n'; return;
        case 't': out += '\t'; return;
        case 'r': out += '\r'; return;
        case 'b': out += '\b'; return;
        case 'f': out += '\f'; return;
        case 'u':
        {
            unsigned code;
            if (!Hex4(code)) { ok = false; return; }
            if (code >= 0xD800 && code <= 0xDBFF)
            {
                if (end - at < 2 || at[0] != '\\' || at[1] != 'u') { ok = false; return; }
                at += 2;
                unsigned low;
                if (!Hex4(low) || low < 0xDC00 || low > 0xDFFF) { ok = false; return; }
                code = 0x10000 + ((code - 0xD800) << 10) + low - 0xDC00;
            }
            else if (code >= 0xDC00 && code <= 0xDFFF) { ok = false; return; }
            AppendUtf8(out, code);
            return;
        }
        default: ok = false; return;
        }
    }
    std::string Text()
    {
        std::string out;
        if (!Eat('"')) { ok = false; return out; }
        while (ok && at < end && *at != '"')
        {
            if (*at == '\\') { at++; Escape(out); }
            else if ((unsigned char)*at < 0x20) { ok = false; return out; }
            else out += *at++;
        }
        if (ok && at < end) at++; else ok = false;
        return out;
    }
    /* An object's members, past its '{'. */
    void Members(Value& v, int depth)
    {
        v.kind = Value::Object;
        if (Eat('}')) return;
        do { std::string name = Text(); if (!Eat(':')) { ok = false; return; } v.members.emplace_back(name, Parse(depth + 1)); } while (ok && Eat(','));
        if (!Eat('}')) ok = false;
    }
    /* An array's items, past its '['. */
    void Items(Value& v, int depth)
    {
        v.kind = Value::Array;
        if (Eat(']')) return;
        do v.items.push_back(Parse(depth + 1)); while (ok && Eat(','));
        if (!Eat(']')) ok = false;
    }
    /* true, false, null or a number. */
    void Literal(Value& v)
    {
        if (end - at >= 4 && !strncmp(at, "true", 4)) { v.kind = Value::Bool; v.boolean = true; at += 4; }
        else if (end - at >= 5 && !strncmp(at, "false", 5)) { v.kind = Value::Bool; at += 5; }
        else if (end - at >= 4 && !strncmp(at, "null", 4)) at += 4;
        else
        {
            const char* start = at;
            if (at < end && *at == '-') ++at;
            if (at == end || !Digit(*at)) { ok = false; return; }
            if (*at == '0') ++at;
            else while (at < end && Digit(*at)) ++at;
            if (at < end && *at == '.')
            {
                ++at;
                if (at == end || !Digit(*at)) { ok = false; return; }
                while (at < end && Digit(*at)) ++at;
            }
            if (at < end && (*at == 'e' || *at == 'E'))
            {
                ++at;
                if (at < end && (*at == '+' || *at == '-')) ++at;
                if (at == end || !Digit(*at)) { ok = false; return; }
                while (at < end && Digit(*at)) ++at;
            }
            v.kind = Value::Number; v.text.assign(start, at);
        }
    }
    Value Parse(int depth)
    {
        Value v;
        Space();
        if (at >= end || depth > 64) { ok = false; return v; }
        if (*at == '{') { at++; Members(v, depth); }
        else if (*at == '[') { at++; Items(v, depth); }
        else if (*at == '"') { v.kind = Value::String; v.text = Text(); }
        else Literal(v);
        return v;
    }
};

void Quote(std::string& out, const std::string& text)
{
    out += '"';
    for (unsigned char c : text)
    {
        if (c == '"' || c == '\\') { out += '\\'; out += (char)c; }
        else if (c < 0x20) { char escaped[8]; snprintf(escaped, sizeof escaped, "\\u%04x", c); out += escaped; }
        else out += (char)c;
    }
    out += '"';
}

void WriteValue(std::string& out, const Value& v, int indent);

void WriteItems(std::string& out, const Value& v, int indent)
{
    if (v.items.empty()) { out += "[]"; return; }
    std::string pad((size_t)indent * 2, ' '), inner((size_t)(indent + 1) * 2, ' ');
    out += "[\n";
    for (size_t i = 0; i < v.items.size(); i++) { out += inner; WriteValue(out, v.items[i], indent + 1); out += i + 1 < v.items.size() ? ",\n" : "\n"; }
    out += pad + "]";
}

void WriteMembers(std::string& out, const Value& v, int indent)
{
    if (v.members.empty()) { out += "{}"; return; }
    std::string pad((size_t)indent * 2, ' '), inner((size_t)(indent + 1) * 2, ' ');
    out += "{\n";
    for (size_t i = 0; i < v.members.size(); i++)
    {
        out += inner; Quote(out, v.members[i].first); out += ": ";
        WriteValue(out, v.members[i].second, indent + 1);
        out += i + 1 < v.members.size() ? ",\n" : "\n";
    }
    out += pad + "}";
}

void WriteValue(std::string& out, const Value& v, int indent)
{
    switch (v.kind)
    {
    case Value::Null: out += "null"; break;
    case Value::Bool: out += v.boolean ? "true" : "false"; break;
    case Value::Number: out += v.text; break;
    case Value::String: Quote(out, v.text); break;
    case Value::Array: WriteItems(out, v, indent); break;
    case Value::Object: WriteMembers(out, v, indent); break;
    }
}
} // namespace

bool Parse(const std::string& text, Value* out, std::string* error)
{
    Reader reader{text.data(), text.data() + text.size()};
    // A UTF-8 BOM is common in Windows-edited preset and configuration files.
    if (text.size() >= 3 && text.compare(0, 3, "\xEF\xBB\xBF") == 0) reader.at += 3;
    Value parsed = reader.Parse(0);
    reader.Space();
    if (reader.ok && reader.at == reader.end) { *out = std::move(parsed); return true; }
    if (error) *error = "not valid JSON near byte " + std::to_string(reader.at - text.data());
    return false;
}

std::string Write(const Value& value)
{
    std::string out;
    WriteValue(out, value, 0);
    return out + "\n";
}

} // namespace hfjson

#include "MiniJson.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

bool FlatJson::getString(const std::string& key, std::string& out) const {
    auto it = strings.find(key);
    if (it == strings.end()) return false;
    out = it->second;
    return true;
}

bool FlatJson::getInt(const std::string& key, int& out) const {
    auto it = numbers.find(key);
    if (it == numbers.end()) return false;
    out = static_cast<int>(it->second);
    return true;
}

bool FlatJson::getArray(const std::string& key, std::vector<int>& out) const {
    auto it = arrays.find(key);
    if (it == arrays.end()) return false;
    out = it->second;
    return true;
}

namespace {

void skipWs(const std::string& s, std::size_t& i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) ++i;
}

bool parseString(const std::string& s, std::size_t& i, std::string& out, std::string& err) {
    if (i >= s.size() || s[i] != '"') { err = "se esperaba una cadena entre comillas"; return false; }
    ++i;
    out.clear();
    while (i < s.size() && s[i] != '"') {
        if (s[i] == '\\' && i + 1 < s.size()) {
            ++i;
            switch (s[i]) {
                case 'n': out += '\n'; break;
                case 't': out += '\t'; break;
                case 'r': out += '\r'; break;
                default:  out += s[i];  break;   // \" \\ \/
            }
        } else {
            out += s[i];
        }
        ++i;
    }
    if (i >= s.size()) { err = "cadena sin cerrar"; return false; }
    ++i;  // comilla final
    return true;
}

bool parseInteger(const std::string& s, std::size_t& i, long long& out, std::string& err) {
    const char* start = s.c_str() + i;
    char* end = nullptr;
    out = std::strtoll(start, &end, 10);
    if (end == start) { err = "se esperaba un numero entero"; return false; }
    i += static_cast<std::size_t>(end - start);
    if (i < s.size() && (s[i] == '.' || s[i] == 'e' || s[i] == 'E')) {
        err = "solo se aceptan numeros enteros";
        return false;
    }
    return true;
}

}  // namespace

bool parseFlatJson(const std::string& s, FlatJson& out, std::string& error) {
    out = FlatJson();
    std::size_t i = 0;
    skipWs(s, i);
    if (i >= s.size() || s[i] != '{') { error = "se esperaba '{'"; return false; }
    ++i;
    skipWs(s, i);
    if (i < s.size() && s[i] == '}') return true;

    while (true) {
        skipWs(s, i);
        std::string key;
        if (!parseString(s, i, key, error)) return false;
        skipWs(s, i);
        if (i >= s.size() || s[i] != ':') { error = "se esperaba ':' despues de \"" + key + "\""; return false; }
        ++i;
        skipWs(s, i);
        if (i >= s.size()) { error = "JSON incompleto"; return false; }

        if (s[i] == '"') {
            std::string v;
            if (!parseString(s, i, v, error)) return false;
            out.strings[key] = v;
        } else if (s[i] == '[') {
            ++i;
            std::vector<int> arr;
            while (true) {
                skipWs(s, i);
                if (i >= s.size()) { error = "lista sin cerrar en \"" + key + "\""; return false; }
                if (s[i] == ']') { ++i; break; }
                if (s[i] == ',' || s[i] == '.') { ++i; continue; }   // separadores y "..."
                long long n;
                if (!parseInteger(s, i, n, error)) { error += " (campo \"" + key + "\")"; return false; }
                arr.push_back(static_cast<int>(n));
            }
            out.arrays[key] = arr;
        } else {
            long long n;
            if (!parseInteger(s, i, n, error)) { error += " (campo \"" + key + "\")"; return false; }
            out.numbers[key] = n;
        }

        skipWs(s, i);
        if (i >= s.size()) { error = "JSON incompleto: falta '}'"; return false; }
        if (s[i] == ',') { ++i; continue; }
        if (s[i] == '}') return true;
        error = "se esperaba ',' o '}'";
        return false;
    }
}

namespace {
std::string quote(const std::string& v) {
    std::string r = "\"";
    for (char c : v) {
        switch (c) {
            case '"':  r += "\\\""; break;
            case '\\': r += "\\\\"; break;
            case '\n': r += "\\n";  break;
            case '\t': r += "\\t";  break;
            case '\r': r += "\\r";  break;
            default:   r += c;
        }
    }
    return r + "\"";
}
}  // namespace

JsonWriter& JsonWriter::add(const std::string& key, const std::string& value) {
    fields_.emplace_back(key, quote(value));
    return *this;
}

JsonWriter& JsonWriter::add(const std::string& key, int value) {
    fields_.emplace_back(key, std::to_string(value));
    return *this;
}

JsonWriter& JsonWriter::add(const std::string& key, const std::vector<int>& value) {
    std::string r = "[";
    for (std::size_t k = 0; k < value.size(); ++k) {
        if (k) r += ", ";
        r += std::to_string(value[k]);
    }
    fields_.emplace_back(key, r + "]");
    return *this;
}

std::string JsonWriter::str() const {
    std::string r = "{\n";
    for (std::size_t k = 0; k < fields_.size(); ++k) {
        r += "    " + quote(fields_[k].first) + ": " + fields_[k].second;
        r += (k + 1 < fields_.size()) ? ",\n" : "\n";
    }
    return r + "}\n";
}

bool readTextFile(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

bool writeTextFile(const std::string& path, const std::string& content) {
    const std::string tmp = path + ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f << content;
        if (!f) return false;
    }
    std::error_code ec;
    std::filesystem::rename(tmp, path, ec);
    return !ec;
}

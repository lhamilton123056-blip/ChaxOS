// MiniJson.h - Lector/escritor mínimo de JSON "plano" (un objeto con textos, enteros y
// listas de enteros), que es lo que usan los archivos del proyecto. Sin dependencias externas.
// El lector tolera los "..." dentro de listas, como en el ejemplo PCBProcessing.json del profe.
#ifndef MINIJSON_H
#define MINIJSON_H

#include <map>
#include <string>
#include <utility>
#include <vector>

struct FlatJson {
    std::map<std::string, std::string>      strings;
    std::map<std::string, long long>        numbers;
    std::map<std::string, std::vector<int>> arrays;

    bool has(const std::string& key) const {
        return strings.count(key) || numbers.count(key) || arrays.count(key);
    }
    bool getString(const std::string& key, std::string& out) const;
    bool getInt(const std::string& key, int& out) const;
    bool getArray(const std::string& key, std::vector<int>& out) const;
};

// false y mensaje en `error` si el texto no es un objeto JSON plano válido.
bool parseFlatJson(const std::string& text, FlatJson& out, std::string& error);

// Construye el JSON conservando el orden en que se agregan los campos.
class JsonWriter {
public:
    JsonWriter& add(const std::string& key, const std::string& value);
    JsonWriter& add(const std::string& key, const char* value) { return add(key, std::string(value)); }
    JsonWriter& add(const std::string& key, int value);
    JsonWriter& add(const std::string& key, const std::vector<int>& value);
    std::string str() const;

private:
    std::vector<std::pair<std::string, std::string>> fields_;  // valor ya codificado
};

// Archivos: la escritura es atómica (archivo temporal + rename) para que otro módulo
// nunca lea un JSON a medias.
bool readTextFile(const std::string& path, std::string& out);
bool writeTextFile(const std::string& path, const std::string& content);

#endif

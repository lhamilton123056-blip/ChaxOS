#include "MiniJson.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

bool JsonPlano::obtenerTexto(const std::string& clave, std::string& salida) const {
    std::map<std::string, std::string>::const_iterator it = textos.find(clave);
    if (it == textos.end()) return false;
    salida = it->second;
    return true;
}

bool JsonPlano::obtenerEntero(const std::string& clave, int& salida) const {
    std::map<std::string, long long>::const_iterator it = numeros.find(clave);
    if (it == numeros.end()) return false;
    salida = static_cast<int>(it->second);
    return true;
}

bool JsonPlano::obtenerLista(const std::string& clave, std::vector<int>& salida) const {
    std::map<std::string, std::vector<int> >::const_iterator it = listas.find(clave);
    if (it == listas.end()) return false;
    salida = it->second;
    return true;
}

// ---------------------------------------------------------------------------
// LECTOR. Recorre el texto letra por letra con un indice "i".
// ---------------------------------------------------------------------------
namespace {

// Salta espacios, tabuladores y saltos de linea
void saltarEspacios(const std::string& s, std::size_t& i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) ++i;
}

// Lee un texto entre comillas: "hola"
bool leerTexto(const std::string& s, std::size_t& i, std::string& resultado, std::string& error) {
    if (i >= s.size() || s[i] != '"') {
        error = "se esperaba un texto entre comillas";
        return false;
    }
    ++i;   // saltamos la comilla de apertura
    resultado.clear();
    while (i < s.size() && s[i] != '"') {
        if (s[i] == '\\' && i + 1 < s.size()) {   // secuencias como \n o \"
            ++i;
            if (s[i] == 'n')      resultado += '\n';
            else if (s[i] == 't') resultado += '\t';
            else if (s[i] == 'r') resultado += '\r';
            else                  resultado += s[i];
        } else {
            resultado += s[i];
        }
        ++i;
    }
    if (i >= s.size()) {
        error = "texto sin cerrar";
        return false;
    }
    ++i;   // saltamos la comilla de cierre
    return true;
}

// Lee un numero entero: 12 o -3
bool leerNumero(const std::string& s, std::size_t& i, long long& resultado, std::string& error) {
    const char* inicio = s.c_str() + i;
    char* fin = nullptr;
    resultado = std::strtoll(inicio, &fin, 10);
    if (fin == inicio) {
        error = "se esperaba un numero entero";
        return false;
    }
    i += static_cast<std::size_t>(fin - inicio);
    if (i < s.size() && (s[i] == '.' || s[i] == 'e' || s[i] == 'E')) {
        error = "solo se aceptan numeros enteros";
        return false;
    }
    return true;
}

// Lee una lista de enteros: [0, 1, 2]. Ignora las comas y los puntos de "...".
bool leerLista(const std::string& s, std::size_t& i, const std::string& clave,
               std::vector<int>& resultado, std::string& error) {
    ++i;   // saltamos el '['
    resultado.clear();
    while (true) {
        saltarEspacios(s, i);
        if (i >= s.size()) {
            error = "lista sin cerrar en \"" + clave + "\"";
            return false;
        }
        if (s[i] == ']') {
            ++i;
            return true;
        }
        if (s[i] == ',' || s[i] == '.') {   // separadores y los "..." de ejemplo
            ++i;
            continue;
        }
        long long n = 0;
        if (!leerNumero(s, i, n, error)) {
            error += " (campo \"" + clave + "\")";
            return false;
        }
        resultado.push_back(static_cast<int>(n));
    }
}

}  // namespace

bool leerJsonPlano(const std::string& s, JsonPlano& resultado, std::string& error) {
    resultado = JsonPlano();
    std::size_t i = 0;

    saltarEspacios(s, i);
    if (i >= s.size() || s[i] != '{') {
        error = "se esperaba '{'";
        return false;
    }
    ++i;
    saltarEspacios(s, i);
    if (i < s.size() && s[i] == '}') return true;   // objeto vacio: {}

    // Cada vuelta del ciclo lee un campo:  "clave": valor
    while (true) {
        saltarEspacios(s, i);
        std::string clave;
        if (!leerTexto(s, i, clave, error)) return false;

        saltarEspacios(s, i);
        if (i >= s.size() || s[i] != ':') {
            error = "se esperaba ':' despues de \"" + clave + "\"";
            return false;
        }
        ++i;
        saltarEspacios(s, i);
        if (i >= s.size()) {
            error = "JSON incompleto";
            return false;
        }

        // El primer caracter del valor dice de que tipo es
        if (s[i] == '"') {
            std::string valor;
            if (!leerTexto(s, i, valor, error)) return false;
            resultado.textos[clave] = valor;
        } else if (s[i] == '[') {
            std::vector<int> lista;
            if (!leerLista(s, i, clave, lista, error)) return false;
            resultado.listas[clave] = lista;
        } else {
            long long n = 0;
            if (!leerNumero(s, i, n, error)) {
                error += " (campo \"" + clave + "\")";
                return false;
            }
            resultado.numeros[clave] = n;
        }

        saltarEspacios(s, i);
        if (i >= s.size()) {
            error = "JSON incompleto: falta '}'";
            return false;
        }
        if (s[i] == ',') {   // hay otro campo despues
            ++i;
            continue;
        }
        if (s[i] == '}') return true;   // termino el objeto
        error = "se esperaba ',' o '}'";
        return false;
    }
}

// ---------------------------------------------------------------------------
// ESCRITOR
// ---------------------------------------------------------------------------
namespace {
// Pone un texto entre comillas, escapando las comillas y diagonales que traiga
std::string conComillas(const std::string& valor) {
    std::string r = "\"";
    for (std::size_t k = 0; k < valor.size(); ++k) {
        char c = valor[k];
        if (c == '"')       r += "\\\"";
        else if (c == '\\') r += "\\\\";
        else if (c == '\n') r += "\\n";
        else if (c == '\t') r += "\\t";
        else if (c == '\r') r += "\\r";
        else                r += c;
    }
    return r + "\"";
}
}  // namespace

EscritorJson& EscritorJson::agregar(const std::string& clave, const std::string& valor) {
    campos_.push_back(std::make_pair(clave, conComillas(valor)));
    return *this;
}

EscritorJson& EscritorJson::agregar(const std::string& clave, int valor) {
    campos_.push_back(std::make_pair(clave, std::to_string(valor)));
    return *this;
}

EscritorJson& EscritorJson::agregar(const std::string& clave, const std::vector<int>& valor) {
    std::string r = "[";
    for (std::size_t k = 0; k < valor.size(); ++k) {
        if (k > 0) r += ", ";
        r += std::to_string(valor[k]);
    }
    campos_.push_back(std::make_pair(clave, r + "]"));
    return *this;
}

std::string EscritorJson::texto() const {
    std::string r = "{\n";
    for (std::size_t k = 0; k < campos_.size(); ++k) {
        r += "    " + conComillas(campos_[k].first) + ": " + campos_[k].second;
        if (k + 1 < campos_.size()) r += ",";
        r += "\n";
    }
    return r + "}\n";
}

// ---------------------------------------------------------------------------
// ARCHIVOS
// ---------------------------------------------------------------------------
bool leerArchivo(const std::string& ruta, std::string& contenido) {
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo) return false;
    std::ostringstream buffer;
    buffer << archivo.rdbuf();
    contenido = buffer.str();
    return true;
}

bool escribirArchivo(const std::string& ruta, const std::string& contenido) {
    const std::string temporal = ruta + ".tmp";
    {
        std::ofstream archivo(temporal, std::ios::binary | std::ios::trunc);
        if (!archivo) return false;
        archivo << contenido;
        if (!archivo) return false;
    }   // aqui se cierra el archivo temporal
    std::error_code ec;
    std::filesystem::rename(temporal, ruta, ec);   // el archivo aparece ya completo
    return !ec;
}

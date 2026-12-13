// MiniJson.h - Lector y escritor MINIMO de JSON, hecho a mano (sin librerias externas).
//
// Solo entiende el JSON "plano" que usan los archivos del proyecto: un objeto con textos,
// numeros enteros y listas de enteros. Ejemplo:
//     { "name": "chrome.app", "ticksRequired": 12, "memoryAssignedBlocks": [0, 1, 2] }
// El lector tolera los "..." dentro de las listas, como en el PCBProcessing.json del profe.
#ifndef MINIJSON_H
#define MINIJSON_H

#include <map>
#include <string>
#include <utility>
#include <vector>

// Lo que se leyo de un JSON: tres "diccionarios" (clave -> valor), uno por tipo de dato.
struct JsonPlano {
    std::map<std::string, std::string>      textos;    // "name": "chrome.app"
    std::map<std::string, long long>        numeros;   // "ticksRequired": 12
    std::map<std::string, std::vector<int>> listas;    // "memoryAssignedBlocks": [0,1,2]

    bool tiene(const std::string& clave) const {
        return textos.count(clave) || numeros.count(clave) || listas.count(clave);
    }
    // Estas tres devuelven true y llenan "salida" si la clave existe; si no, devuelven false.
    bool obtenerTexto(const std::string& clave, std::string& salida) const;
    bool obtenerEntero(const std::string& clave, int& salida) const;
    bool obtenerLista(const std::string& clave, std::vector<int>& salida) const;
};

// Lee un texto JSON. Devuelve false (y explica el problema en "error") si no es valido.
bool leerJsonPlano(const std::string& texto, JsonPlano& resultado, std::string& error);

// Arma un JSON campo por campo, en el orden en que se agregan.
//   EscritorJson w;
//   w.agregar("pid", 2).agregar("name", "chrome.app");
//   std::string json = w.texto();
class EscritorJson {
public:
    EscritorJson& agregar(const std::string& clave, const std::string& valor);
    EscritorJson& agregar(const std::string& clave, const char* valor) { return agregar(clave, std::string(valor)); }
    EscritorJson& agregar(const std::string& clave, int valor);
    EscritorJson& agregar(const std::string& clave, const std::vector<int>& valor);
    std::string texto() const;

private:
    std::vector<std::pair<std::string, std::string>> campos_;   // (clave, valor ya escrito)
};

// Archivos. La escritura es "atomica": primero se escribe un archivo temporal y luego se le
// cambia el nombre, para que otro modulo (la MMU) nunca lea un JSON a medias.
bool leerArchivo(const std::string& ruta, std::string& contenido);
bool escribirArchivo(const std::string& ruta, const std::string& contenido);

#endif

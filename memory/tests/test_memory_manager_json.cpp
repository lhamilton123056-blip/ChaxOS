#include "../MemoryManager.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

static std::size_t extraerNumero(const std::string& texto, const std::string& clave, std::size_t porDefecto) {
    std::string patron = "\"" + clave + "\"";
    auto pos = texto.find(patron);
    if (pos == std::string::npos) return porDefecto;
    pos = texto.find(':', pos);
    if (pos == std::string::npos) return porDefecto;
    ++pos;
    while (pos < texto.size() && !std::isdigit(static_cast<unsigned char>(texto[pos]))) {
        ++pos;
    }
    if (pos >= texto.size()) return porDefecto;
    return static_cast<std::size_t>(std::stoull(texto.substr(pos)));
}

static std::string extraerString(const std::string& bloque, const std::string& clave) {
    std::string patron = "\"" + clave + "\"";
    auto pos = bloque.find(patron);
    if (pos == std::string::npos) return "";
    pos = bloque.find(':', pos);
    if (pos == std::string::npos) return "";
    pos = bloque.find('"', pos);
    if (pos == std::string::npos) return "";
    ++pos;
    auto fin = bloque.find('"', pos);
    if (fin == std::string::npos) return "";
    return bloque.substr(pos, fin - pos);
}

int main() {
    std::ifstream in("memory/tests/memory_test_cases.json");
    if (!in.is_open()) {
        std::cerr << "Error al abrir memory/tests/memory_test_cases.json\n";
        return 1;
    }

    std::ostringstream ss;
    ss << in.rdbuf();
    std::string contenido = ss.str();

    MemoryConfig cfg;
    auto posOps = contenido.find("\"operaciones\"");
    std::string seccionConfig = (posOps == std::string::npos) ? contenido : contenido.substr(0, posOps);

    cfg.ramBytes = extraerNumero(seccionConfig, "ramBytes", 256);
    cfg.pageSize = extraerNumero(seccionConfig, "pageSize", 64);
    cfg.swapCapacity = extraerNumero(seccionConfig, "swapCapacity", 8);

    MemoryManager mm(cfg);

    if (posOps != std::string::npos) {
        std::size_t idx = posOps;
        while ((idx = contenido.find('{', idx)) != std::string::npos) {
            auto finObj = contenido.find('}', idx);
            if (finObj == std::string::npos) break;
            std::string obj = contenido.substr(idx, finObj - idx + 1);
            std::string accion = extraerString(obj, "accion");

            if (accion == "alloc") {
                int pid = static_cast<int>(extraerNumero(obj, "pid", 0));
                std::size_t bytes = extraerNumero(obj, "bytes", 0);
                mm.allocateProcess(pid, bytes);
            } else if (accion == "access") {
                int pid = static_cast<int>(extraerNumero(obj, "pid", 0));
                int page = static_cast<int>(extraerNumero(obj, "page", 0));
                mm.accessPage(pid, page);
            } else if (accion == "free") {
                int pid = static_cast<int>(extraerNumero(obj, "pid", 0));
                mm.liberarProceso(pid);
            } else if (accion == "estado") {
                mm.consultarEstado();
            } else if (accion == "mapa") {
                mm.printMemoryMap();
            }

            idx = finObj + 1;
        }
    }

    return 0;
}
// ChaxOS - simulador didáctico de sistema operativo.
// Flujo: CSV -> Sistema de Archivos -> PCB (Round Robin) -> MMU. Ver docs/flujo_general.md.
//
// Uso: chaxos [opciones]
//   --config <archivo>   parámetros (por defecto config/simulation_config.json si existe)
//   --csv <archivo>      CSV de procesos (por defecto <root>/Archivos/DatosEntrada.csv)
//   --root <carpeta>     carpeta de trabajo (por defecto simulacion)
//   --quantum <n>  --ram <MB>  --frame <MB>  --disk <MB>  --block <MB>  --max-ticks <n>
//   --quiet              solo el resumen final
//   --help
#include <cstdlib>
#include <iostream>
#include <string>
#include "MiniJson.h"
#include "Simulator.h"

namespace {
void usage() {
    std::cout <<
        "Uso: chaxos [opciones]\n"
        "  --config <archivo>   parametros (por defecto config/simulation_config.json si existe)\n"
        "  --csv <archivo>      CSV de procesos (por defecto <root>/Archivos/DatosEntrada.csv)\n"
        "  --root <carpeta>     carpeta de trabajo (por defecto simulacion)\n"
        "  --quantum <n>        ticks por turno de Round Robin\n"
        "  --ram <MB>  --frame <MB>   RAM total y tamano de marco\n"
        "  --disk <MB> --block <MB>   disco total y tamano de bloque\n"
        "  --max-ticks <n>      tope de seguridad\n"
        "  --quiet              solo el resumen final\n";
}

bool parsePositive(const std::string& text, int& out) {
    if (text.empty()) return false;
    for (char c : text) if (c < '0' || c > '9') return false;
    try { out = std::stoi(text); } catch (...) { return false; }
    return out >= 1;
}

void loadConfig(const std::string& path, SimConfig& c, bool required) {
    std::string text, err;
    FlatJson j;
    if (!readTextFile(path, text)) {
        if (required) { std::cerr << "No se pudo leer la configuracion: " << path << "\n"; std::exit(1); }
        return;
    }
    if (!parseFlatJson(text, j, err)) { std::cerr << "Configuracion invalida (" << path << "): " << err << "\n"; std::exit(1); }
    j.getInt("quantum", c.quantum);  j.getInt("ramMB", c.ramMB);     j.getInt("frameMB", c.frameMB);
    j.getInt("diskMB", c.diskMB);    j.getInt("blockMB", c.blockMB); j.getInt("maxTicks", c.maxTicks);
    j.getString("root", c.root);     j.getString("csv", c.csv);
}
}  // namespace

int main(int argc, char** argv) {
    SimConfig cfg;
    std::string configPath = "config/simulation_config.json";
    bool configGiven = false, quiet = false;

    // 1.ª pasada: --config (los demás argumentos tienen prioridad sobre el archivo)
    for (int i = 1; i < argc; ++i)
        if (std::string(argv[i]) == "--config" && i + 1 < argc) { configPath = argv[i + 1]; configGiven = true; }
    loadConfig(configPath, cfg, configGiven);

    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&](const char* name) -> std::string {
            if (i + 1 >= argc) { std::cerr << "Falta el valor de " << name << "\n"; std::exit(1); }
            return argv[++i];
        };
        auto number = [&](const char* name, int& out) {
            std::string v = next(name);
            if (!parsePositive(v, out)) { std::cerr << name << " debe ser un entero >= 1 (recibido \"" << v << "\")\n"; std::exit(1); }
        };
        if (a == "--help" || a == "-h") { usage(); return 0; }
        else if (a == "--config")    next("--config");
        else if (a == "--csv")       cfg.csv = next("--csv");
        else if (a == "--root")      cfg.root = next("--root");
        else if (a == "--quantum")   number("--quantum", cfg.quantum);
        else if (a == "--ram")       number("--ram", cfg.ramMB);
        else if (a == "--frame")     number("--frame", cfg.frameMB);
        else if (a == "--disk")      number("--disk", cfg.diskMB);
        else if (a == "--block")     number("--block", cfg.blockMB);
        else if (a == "--max-ticks") number("--max-ticks", cfg.maxTicks);
        else if (a == "--quiet")     quiet = true;
        else { std::cerr << "Opcion desconocida: " << a << "\n"; usage(); return 1; }
    }

    std::cout << "ChaxOS | Round Robin quantum=" << cfg.quantum << " | RAM " << cfg.ramMB << " MB (marcos de "
              << cfg.frameMB << " MB) | disco " << cfg.diskMB << " MB (bloques de " << cfg.blockMB << " MB)\n\n";

    SimResult r = runSimulation(cfg, quiet ? nullptr : &std::cout);
    if (!r.error.empty()) { std::cerr << "\nNo se pudo ejecutar la simulacion: " << r.error << "\n"; return 1; }

    std::cout << "\n===== Resumen =====\n";
    std::cout << "Apps instaladas por el Sistema de Archivos: " << r.installed << "\n";
    if (!r.fsErrors.empty()) {
        std::cout << "Filas del CSV rechazadas:\n";
        for (const std::string& e : r.fsErrors) std::cout << "  - " << e << "\n";
    }
    std::cout << "Ticks simulados: " << r.ticks << "\n";
    std::cout << "Orden de CPU por tick (0 = ociosa):\n";
    for (std::size_t t = 0; t < r.trace.size(); ++t) std::cout << r.trace[t] << (t + 1 < r.trace.size() ? " " : "\n");
    std::cout << "Procesos terminados:\n";
    for (const Notification& n : r.notifications)
        std::cout << "  tick " << n.tick << ": PID " << n.pid << " (" << n.name << ") " << n.text << "\n";
    std::cout << "Memoria al final: " << r.freeFramesAtEnd << "/" << r.totalFrames << " marcos libres\n";

    if (r.stalled) { std::cout << "\nATENCION: quedaron procesos esperando memoria que nunca se va a liberar (piden mas RAM de la que existe).\n"; return 2; }
    if (r.maxTicksReached) { std::cout << "\nATENCION: se alcanzo el tope de " << cfg.maxTicks << " ticks sin terminar.\n"; return 2; }
    return 0;
}

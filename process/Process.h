// Process.h - Aqui se define que ES un proceso y cuales son sus estados.
// Todos los demas archivos del PCB usan esto.
// Los nombres de los campos del JSON (name, ticksRequired, status...) los puso el profe y
// NO se traducen; solo cambia el nombre de las variables dentro del programa.
#ifndef PROCESS_H
#define PROCESS_H

#include <cctype>
#include <string>
#include <vector>

// El PID 1 es el "sistema" (el papa de todos). Los procesos de usuario empiezan en el PID 2
// y su PPID siempre es 1 (igual que en los JSON del profe).
const int PID_SISTEMA = 1;

// Los estados que puede tener un proceso:
//   NUEVO      : lo acaba de leer el PCB de la carpeta Ejecucion
//   LISTO      : la MMU ya le dio memoria; espera su turno de CPU
//   EJECUTANDO : tiene la CPU
//   ESPERANDO  : la MMU no tuvo memoria suficiente ("Memory Pending")
//   ZOMBIE     : sus ticks llegaron a 0 pero nadie lo marco como terminado (lo marca la MMU)
//   TERMINADO  : ya acabo; la MMU libera su memoria y el PCB borra su archivo un tick despues
enum class Estado { NUEVO, LISTO, EJECUTANDO, ESPERANDO, ZOMBIE, TERMINADO };

// Los datos que llegan en el archivo PCBInput.json
struct DatosEntrada {
    std::string nombre;
    int prioridad = 0;          // Round Robin NO la usa; solo se guarda y se pasa a la MMU
    int ticksRequeridos = 0;
    int memoriaMB = 0;
};

// Todo lo que sabemos de un proceso (es el contenido de PCBProcessing.json)
struct Proceso {
    int pid = 0;
    int ppid = PID_SISTEMA;
    std::string nombre;
    int prioridad = 0;
    int ticksRequeridos = 0;
    int ticksRestantes = 0;                 // empieza igual a ticksRequeridos
    int memoriaMB = 0;
    std::vector<int> bloques;               // bloques de memoria; los escribe la MMU
    Estado estado = Estado::NUEVO;
    std::string descripcion;                // por ejemplo "Memory Pending" cuando esta ESPERANDO
    int quantumRestante = 0;                // cuantos ticks le quedan de su turno de CPU
};

// Convierte el estado al texto que se escribe en el campo "status" del JSON.
// Para ESPERANDO se usa "WAITING_MEMORY", igual que en el JSON de muestra del profe.
inline std::string estadoATexto(Estado e) {
    switch (e) {
        case Estado::NUEVO:      return "NEW";
        case Estado::LISTO:      return "READY";
        case Estado::EJECUTANDO: return "RUNNING";
        case Estado::ESPERANDO:  return "WAITING_MEMORY";
        case Estado::ZOMBIE:     return "ZOMBIE";
        case Estado::TERMINADO:  return "TERMINATED";
    }
    return "UNKNOWN";
}

// Convierte el texto del JSON a un estado (sin importar mayusculas o minusculas).
// Devuelve false si el texto no es un estado conocido.
inline bool textoAEstado(const std::string& texto, Estado& resultado) {
    std::string t;
    for (std::size_t i = 0; i < texto.size(); ++i)
        t += static_cast<char>(std::toupper(static_cast<unsigned char>(texto[i])));

    if (t == "NEW")                              { resultado = Estado::NUEVO;      return true; }
    if (t == "READY")                            { resultado = Estado::LISTO;      return true; }
    if (t == "RUNNING")                          { resultado = Estado::EJECUTANDO; return true; }
    if (t == "WAITING" || t == "WAITING_MEMORY") { resultado = Estado::ESPERANDO;  return true; }
    if (t == "ZOMBIE")                           { resultado = Estado::ZOMBIE;     return true; }
    if (t == "TERMINATED" || t == "TERMINADO")   { resultado = Estado::TERMINADO;  return true; }
    return false;
}

// El texto que acompana al estado. El PDF pide "Memory Pending" cuando esta esperando.
inline std::string descripcionDelEstado(Estado e) {
    if (e == Estado::ESPERANDO) return "Memory Pending";
    return "";
}

// Dice si se puede pasar de un estado a otro (reglas del flujo del profe):
//   NUEVO      -> LISTO o ESPERANDO               (lo decide la MMU)
//   ESPERANDO  -> LISTO o ZOMBIE                  (LISTO cuando ya hay memoria)
//   LISTO      -> EJECUTANDO o ZOMBIE
//   EJECUTANDO -> LISTO (se acabo el quantum), TERMINADO (ticks en 0) o ZOMBIE
//   ZOMBIE     -> TERMINADO                       (el PCB lo "recoge")
//   TERMINADO  -> ya no cambia
inline bool transicionValida(Estado desde, Estado hacia) {
    switch (desde) {
        case Estado::NUEVO:
            return hacia == Estado::LISTO || hacia == Estado::ESPERANDO;
        case Estado::ESPERANDO:
            return hacia == Estado::LISTO || hacia == Estado::ZOMBIE;
        case Estado::LISTO:
            return hacia == Estado::EJECUTANDO || hacia == Estado::ZOMBIE;
        case Estado::EJECUTANDO:
            return hacia == Estado::LISTO || hacia == Estado::TERMINADO || hacia == Estado::ZOMBIE;
        case Estado::ZOMBIE:
            return hacia == Estado::TERMINADO;
        case Estado::TERMINADO:
            return false;
    }
    return false;
}

#endif

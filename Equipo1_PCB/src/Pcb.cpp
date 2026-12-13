#include "Pcb.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include "PcbFiles.h"

namespace fs = std::filesystem;   // "fs" es un atajo para escribir menos

namespace {
// Cambios de estado que la MMU SI tiene permitido hacer en el archivo de Ejecucion.
// Cualquier otro cambio se ignora.
bool mmuPuedeCambiar(Estado desde, Estado hacia) {
    if (desde == Estado::NUEVO) {
        return hacia == Estado::LISTO || hacia == Estado::ESPERANDO;
    }
    if (desde == Estado::ESPERANDO) {
        return hacia == Estado::LISTO || hacia == Estado::ZOMBIE;
    }
    if (desde == Estado::LISTO || desde == Estado::EJECUTANDO) {
        return hacia == Estado::ZOMBIE;
    }
    return false;
}
}  // namespace

GestorPcb::GestorPcb(const ConfigPcb& config)
    : config_(config), enCpu_(0), tick_(0) {
    if (config_.quantum < 1) config_.quantum = 1;

    // Crea las carpetas si no existen
    std::error_code ec;
    fs::create_directories(config_.carpetaEjecucion, ec);
    fs::create_directories(config_.carpetaAsignacion, ec);
}

std::string GestorPcb::rutaEjecucion(const Proceso& p) const {
    return (fs::path(config_.carpetaEjecucion) / nombreArchivoEjecucion(p)).string();
}

std::string GestorPcb::rutaAsignacion(const Proceso& p) const {
    return (fs::path(config_.carpetaAsignacion) / nombreArchivoAsignacion(p)).string();
}

void GestorPcb::decir(const std::string& texto) {
    if (config_.bitacora != nullptr) {
        *config_.bitacora << "[tick " << tick_ << "] " << texto << "\n";
    }
}

void GestorPcb::notificar(const Proceso& p, const std::string& texto) {
    Notificacion n;
    n.tick = tick_;
    n.pid = p.pid;
    n.nombre = p.nombre;
    n.texto = texto;
    notificaciones_.push_back(n);
    decir("NOTIFICACION PID " + std::to_string(p.pid) + " (" + p.nombre + "): " + texto);
}

// ---------------------------------------------------------------------------
// Un tick completo: los pasos del flujo, en orden.
// ---------------------------------------------------------------------------
void GestorPcb::tick() {
    ++tick_;
    borrarTerminados();
    admitirNuevos();
    leerCambiosDeMmu();
    ejecutarUnTick();
    guardarArchivos();
}

// PASO 14: un tick despues de detectar un TERMINADO, se elimina su archivo de Ejecucion.
// (La memoria ya la libero la MMU en cuanto vio el estado, paso 13.)
void GestorPcb::borrarTerminados() {
    int pid = 0;
    while (porBorrar_.sacar(pid)) {
        Proceso* p = registro_.buscar(pid);
        if (p == nullptr) continue;

        std::error_code ec;
        fs::remove(rutaEjecucion(*p), ec);
        decir("PID " + std::to_string(pid) + " (" + p->nombre + ") eliminado de Ejecucion");
        registro_.eliminar(pid);
    }
}

// PASOS 4 y 5: leer los PCBInput.json nuevos (status NEW) de Ejecucion y avisarle a la MMU
// escribiendo un MMUInput.json en Asignacion.
void GestorPcb::admitirNuevos() {
    // Hace una lista con todos los .json que hay en la carpeta Ejecucion
    std::vector<fs::path> archivos;
    std::error_code ec;
    for (const fs::directory_entry& entrada : fs::directory_iterator(config_.carpetaEjecucion, ec)) {
        if (entrada.is_regular_file() && entrada.path().extension() == ".json") {
            archivos.push_back(entrada.path());
        }
    }
    std::sort(archivos.begin(), archivos.end());   // siempre en el mismo orden

    for (std::size_t i = 0; i < archivos.size(); ++i) {
        const fs::path& ruta = archivos[i];

        std::string texto, error;
        JsonPlano json;
        if (!leerArchivo(ruta.string(), texto)) continue;

        if (!leerJsonPlano(texto, json, error)) {
            decir("archivo invalido " + ruta.filename().string() + ": " + error);
            fs::rename(ruta, ruta.string() + ".error", ec);   // se aparta para no reintentarlo cada tick
            continue;
        }
        if (json.tiene("pid")) continue;   // ya tiene PID: es un archivo de control del PCB, no uno nuevo

        DatosEntrada datos;
        if (!leerPcbInput(json, datos, error)) {
            decir("PCBInput invalido " + ruta.filename().string() + ": " + error);
            fs::rename(ruta, ruta.string() + ".error", ec);
            continue;
        }

        // Es un proceso nuevo y valido: se registra y se le asigna PID
        int pid = registro_.crear(datos, PID_SISTEMA);
        const Proceso& p = *registro_.buscar(pid);

        escribirArchivo(rutaEjecucion(p), crearJsonProcessing(p));   // su archivo de control
        fs::remove(ruta, ec);                                        // el archivo de entrada ya se uso
        escribirArchivo(rutaAsignacion(p), crearJsonMmu(p));         // aviso para la MMU

        decir("NEW pid=" + std::to_string(pid) + " ppid=" + std::to_string(p.ppid) + " " + p.nombre +
              " (" + std::to_string(p.ticksRequeridos) + " ticks, " + std::to_string(p.memoriaMB) +
              " MB) enviado a la MMU");
    }
}

// Lee lo que la MMU escribio en Ejecucion: LISTO / ESPERANDO / ZOMBIE y los bloques de memoria.
void GestorPcb::leerCambiosDeMmu() {
    std::vector<int> todos = registro_.pids();

    for (std::size_t i = 0; i < todos.size(); ++i) {
        int pid = todos[i];
        Proceso* p = registro_.buscar(pid);
        if (p == nullptr) continue;

        // Lee el archivo del proceso, tal como lo dejo la MMU
        std::string texto, error;
        JsonPlano json;
        Proceso delArchivo;
        if (!leerArchivo(rutaEjecucion(*p), texto)) continue;   // todavia no existe o ya se borro
        if (!leerJsonPlano(texto, json, error) || !leerPcbProcessing(json, delArchivo, error)) {
            decir("no se pudo leer el archivo de PID " + std::to_string(pid) + ": " + error);
            continue;
        }

        // Los bloques de memoria los decide la MMU, asi que siempre se copian
        p->bloques = delArchivo.bloques;

        // Si el estado es el mismo, solo se actualiza la descripcion de ESPERANDO
        if (delArchivo.estado == p->estado) {
            if (p->estado == Estado::ESPERANDO && !delArchivo.descripcion.empty()) {
                p->descripcion = delArchivo.descripcion;
            }
            continue;
        }

        // Si la MMU hizo un cambio que no esta permitido, se ignora
        if (!mmuPuedeCambiar(p->estado, delArchivo.estado)) {
            decir("PID " + std::to_string(pid) + ": cambio " + estadoATexto(p->estado) + "->" +
                  estadoATexto(delArchivo.estado) + " en el archivo no esta permitido; se ignora");
            continue;
        }
        if (registro_.cambiarEstado(pid, delArchivo.estado) != ResultadoCambio::OK) continue;

        // Segun el nuevo estado, el PCB hace lo que le toca
        if (delArchivo.estado == Estado::LISTO) {
            // La MMU le dio memoria: entra a la fila de Round Robin
            if (!listos_.contiene(pid)) listos_.agregar(pid);
            decir("PID " + std::to_string(pid) + " (" + p->nombre + ") READY: " +
                  std::to_string(p->bloques.size()) + " bloques de memoria asignados");

        } else if (delArchivo.estado == Estado::ESPERANDO) {
            // No hubo memoria suficiente: "Memory Pending"
            if (!delArchivo.descripcion.empty()) p->descripcion = delArchivo.descripcion;
            decir("PID " + std::to_string(pid) + " (" + p->nombre + ") WAITING: " + p->descripcion);

        } else if (delArchivo.estado == Estado::ZOMBIE) {
            // La MMU lo marco ZOMBIE (ticks = 0 sin estar TERMINADO): se saca de la fila,
            // se "recoge" (ZOMBIE -> TERMINADO) y su archivo se borrara el tick siguiente.
            listos_.quitar(pid);
            if (enCpu_ == pid) enCpu_ = 0;
            decir("PID " + std::to_string(pid) + " (" + p->nombre + ") ZOMBIE detectado");
            registro_.cambiarEstado(pid, Estado::TERMINADO);
            p->quantumRestante = 0;
            notificar(*p, "TERMINATED (recogido desde ZOMBIE)");
            porBorrar_.agregar(pid);
        }
    }
}

// PASOS 8 y 9: Round Robin.
// Un proceso se queda con la CPU hasta gastar su quantum; luego vuelve al final de la fila.
// La prioridad NO interviene.
void GestorPcb::ejecutarUnTick() {
    Proceso* actual = nullptr;

    // 1) Si alguien ya tiene la CPU y sigue EJECUTANDO, continua el mismo
    if (enCpu_ != 0) {
        actual = registro_.buscar(enCpu_);
        if (actual == nullptr || actual->estado != Estado::EJECUTANDO) {
            enCpu_ = 0;
            actual = nullptr;
        }
    }

    // 2) Si la CPU esta libre, entra el primero de la fila de LISTOS
    if (actual == nullptr) {
        int pid = 0;
        while (listos_.sacar(pid)) {
            Proceso* candidato = registro_.buscar(pid);
            if (candidato != nullptr && candidato->estado == Estado::LISTO) {
                actual = candidato;   // este es el elegido
                break;
            }
            // si no, era un PID viejo (ya no existe o ya no esta LISTO) y se descarta
        }
        if (actual != nullptr) {
            registro_.cambiarEstado(actual->pid, Estado::EJECUTANDO);
            actual->quantumRestante = config_.quantum;
            enCpu_ = actual->pid;
        }
    }

    // 3) Se anota quien uso la CPU en este tick (0 = nadie)
    historial_.push_back(actual != nullptr ? actual->pid : 0);
    if (actual == nullptr) {
        decir("CPU ociosa (no hay procesos READY)");
        return;
    }

    // 4) Se ejecuta UN tick: baja el tiempo que le falta y el quantum que le queda
    --actual->ticksRestantes;
    --actual->quantumRestante;
    decir("RUNNING pid=" + std::to_string(actual->pid) + " " + actual->nombre +
          " ticksRemaining=" + std::to_string(actual->ticksRestantes) + "/" +
          std::to_string(actual->ticksRequeridos) +
          " quantumRemaining=" + std::to_string(actual->quantumRestante));

    // 5) Que paso despues del tick?
    if (actual->ticksRestantes <= 0) {
        // Ya termino todo su trabajo: TERMINADO. Su archivo se borra en el tick siguiente.
        actual->ticksRestantes = 0;
        registro_.cambiarEstado(actual->pid, Estado::TERMINADO);
        actual->quantumRestante = 0;
        notificar(*actual, "TERMINATED");
        porBorrar_.agregar(actual->pid);
        enCpu_ = 0;
    } else if (actual->quantumRestante <= 0) {
        // Se le acabo su turno pero le falta trabajo: regresa al final de la fila
        registro_.cambiarEstado(actual->pid, Estado::LISTO);
        actual->quantumRestante = 0;
        listos_.agregar(actual->pid);
        decir("quantum agotado: pid=" + std::to_string(actual->pid) +
              " vuelve a READY (al final de la cola)");
        enCpu_ = 0;
    }
}

// PASO 10: escribe los ticks restantes y el estado en Ejecucion y en Asignacion.
// En Asignacion solo se actualiza si el archivo todavia existe (la MMU lo borra al leerlo, paso 6).
void GestorPcb::guardarArchivos() {
    std::vector<int> todos = registro_.pids();

    for (std::size_t i = 0; i < todos.size(); ++i) {
        const Proceso* p = registro_.buscar(todos[i]);
        if (p == nullptr) continue;

        escribirArchivo(rutaEjecucion(*p), crearJsonProcessing(*p));

        std::error_code ec;
        if (fs::exists(rutaAsignacion(*p), ec)) {
            escribirArchivo(rutaAsignacion(*p), crearJsonMmu(*p));
        }
    }
}

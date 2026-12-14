// test_pcb.cpp - Pruebas del PCB: formato JSON del profe, flujo de 14 pasos y Round Robin.
// Compilar y correr con:  make test
//
// Cada PROBAR(descripcion, condicion) imprime [OK] o [FAIL]. Las pruebas crean carpetas
// temporales en "test_tmp" y la borran al final.
#include <filesystem>
#include <iostream>
#include "Pcb.h"
#include "PcbFiles.h"
#include "StubMmu.h"

namespace fs = std::filesystem;

static int buenas = 0;
static int malas = 0;

#define PROBAR(descripcion, condicion) \
    do { \
        if (condicion) { ++buenas; std::cout << "[OK]   " << descripcion << "\n"; } \
        else           { ++malas;  std::cout << "[FAIL] " << descripcion << "\n"; } \
    } while (0)

typedef std::vector<int> Lista;

static const std::string CARPETA_PRUEBAS = "test_tmp";

// Un "ambiente" de prueba: sus propias carpetas Ejecucion y Asignacion, limpias.
struct Ambiente {
    ConfigPcb config;

    Ambiente(const std::string& nombre, int quantum) {
        fs::remove_all(CARPETA_PRUEBAS + "/" + nombre);
        config.carpetaEjecucion = CARPETA_PRUEBAS + "/" + nombre + "/Ejecucion";
        config.carpetaAsignacion = CARPETA_PRUEBAS + "/" + nombre + "/Asignacion";
        config.quantum = quantum;
        fs::create_directories(config.carpetaEjecucion);
    }

    // Deja un PCBInput.json en Ejecucion (como lo haria el Sistema de Archivos)
    void dejarProceso(const std::string& nombre, int prioridad, int memoria, int ticks,
                      const std::string& status = "NEW") {
        EscritorJson w;
        w.agregar("name", nombre);
        w.agregar("requiredMemoryMB", memoria);
        w.agregar("priority", prioridad);
        w.agregar("ticksRequired", ticks);
        w.agregar("status", status);
        escribirArchivo(config.carpetaEjecucion + "/" + nombre + ".json", w.texto());
    }
};

// Lee un archivo completo como texto
static std::string leerTodo(const std::string& ruta) {
    std::string s;
    leerArchivo(ruta, s);
    return s;
}

// Toma una parte de una lista: desde la posicion "desde" hasta "hasta" (sin incluir "hasta")
static Lista parte(const Lista& v, std::size_t desde, std::size_t hasta) {
    return Lista(v.begin() + desde, v.begin() + hasta);
}

int main() {
    std::cout << "== Archivos de muestra del profe ==\n";
    {
        JsonPlano json;
        std::string error;
        DatosEntrada entrada;
        PROBAR("PCBInput.json de muestra se lee",
               leerJsonPlano(leerTodo("data/muestras_profe/PCBInput.json"), json, error) &&
               leerPcbInput(json, entrada, error));
        PROBAR("campos: chrome.app, 20 MB, prioridad 3, 12 ticks",
               entrada.nombre == "chrome.app" && entrada.memoriaMB == 20 &&
               entrada.prioridad == 3 && entrada.ticksRequeridos == 12);

        Proceso p;
        PROBAR("PCBProcessing.json de muestra (con '...') se lee",
               leerJsonPlano(leerTodo("data/muestras_profe/PCBProcessing.json"), json, error) &&
               leerPcbProcessing(json, p, error));
        PROBAR("pid 2, ppid 1, ESPERANDO, bloques 0,1,2",
               p.pid == 2 && p.ppid == 1 && p.estado == Estado::ESPERANDO && p.bloques == Lista({0, 1, 2}));

        Proceso q = p;
        q.bloques = Lista({4, 5});
        q.estado = Estado::LISTO;
        q.descripcion = "";
        JsonPlano json2;
        Proceso leido;
        PROBAR("escribir y volver a leer PCBProcessing da lo mismo",
               leerJsonPlano(crearJsonProcessing(q), json2, error) &&
               leerPcbProcessing(json2, leido, error) &&
               leido.pid == 2 && leido.estado == Estado::LISTO &&
               leido.bloques == Lista({4, 5}) && leido.ticksRestantes == 12);

        JsonPlano json3;
        leerJsonPlano(crearJsonMmu(q), json3, error);
        PROBAR("MMUInput tiene los campos del profe",
               json3.tiene("pid") && json3.tiene("ppid") && json3.tiene("name") &&
               json3.tiene("priority") && json3.tiene("ticksRemaining") &&
               json3.tiene("requiredMemoryMB") && json3.tiene("status"));

        JsonPlano muestra;
        leerJsonPlano(leerTodo("data/muestras_profe/MMUInput.json"), muestra, error);
        PROBAR("MMUInput de muestra: mismas claves que las que escribimos",
               muestra.numeros.size() == json3.numeros.size() && muestra.textos.size() == json3.textos.size());
    }

    std::cout << "== Entradas invalidas ==\n";
    {
        JsonPlano json;
        std::string error;
        DatosEntrada entrada;
        PROBAR("JSON roto se rechaza", !leerJsonPlano("{ \"name\": ", json, error));

        leerJsonPlano("{\"name\":\"x\",\"requiredMemoryMB\":5,\"ticksRequired\":0,\"status\":\"NEW\"}", json, error);
        PROBAR("ticksRequired 0 se rechaza", !leerPcbInput(json, entrada, error));

        leerJsonPlano("{\"name\":\"x\",\"requiredMemoryMB\":5,\"ticksRequired\":3,\"status\":\"READY\"}", json, error);
        PROBAR("PCBInput con status distinto de NEW se rechaza", !leerPcbInput(json, entrada, error));

        leerJsonPlano("{\"name\":\"x\",\"ticksRequired\":3,\"status\":\"NEW\"}", json, error);
        PROBAR("falta requiredMemoryMB se rechaza", !leerPcbInput(json, entrada, error));

        Ambiente amb("malo", 2);
        escribirArchivo(amb.config.carpetaEjecucion + "/roto.json", "{ no es json");
        GestorPcb pcb(amb.config);
        pcb.tick();
        PROBAR("archivo roto no crea proceso y se aparta (.error)",
               pcb.registro().estaVacio() && fs::exists(amb.config.carpetaEjecucion + "/roto.json.error"));
    }

    std::cout << "== Pasos 4-5: admision y archivo para la MMU ==\n";
    {
        Ambiente amb("admision", 2);
        amb.dejarProceso("chrome.app", 3, 20, 3);
        GestorPcb pcb(amb.config);
        pcb.tick();
        const Proceso* p = pcb.registro().buscar(2);
        PROBAR("PID 2, PPID 1, estado NUEVO", p != nullptr && p->ppid == 1 && p->estado == Estado::NUEVO);
        PROBAR("archivo de entrada consumido y archivo de control creado",
               !fs::exists(amb.config.carpetaEjecucion + "/chrome.app.json") &&
               fs::exists(amb.config.carpetaEjecucion + "/2_chrome.app.json"));
        PROBAR("MMUInput escrito en Asignacion", fs::exists(amb.config.carpetaAsignacion + "/2_chrome.app.mmu.json"));
        PROBAR("tick 1 sin LISTOS: CPU ociosa", pcb.historialCpu() == Lista({0}));
    }

    std::cout << "== Round Robin (quantum 2) con MMU simulada ==\n";
    {
        Ambiente amb("rr", 2);
        amb.dejarProceso("A", 1, 8, 3);
        amb.dejarProceso("B", 9, 8, 3);   // prioridades distintas: no deben influir
        GestorPcb pcb(amb.config);
        MmuSimulada mmu(amb.config.carpetaEjecucion, amb.config.carpetaAsignacion);
        for (int i = 0; i < 12; ++i) {
            pcb.tick();
            mmu.paso();
        }
        PROBAR("orden de CPU: A A B B A B (quantum 2, sin mirar prioridad)",
               pcb.historialCpu().size() >= 7 && parte(pcb.historialCpu(), 1, 7) == Lista({2, 2, 3, 3, 2, 3}));
        PROBAR("dos notificaciones de terminados con PID y nombre",
               pcb.notificaciones().size() == 2 && pcb.notificaciones()[0].nombre == "A" &&
               pcb.notificaciones()[0].pid == 2);
        PROBAR("paso 14: ambos eliminados del registro y de Ejecucion",
               pcb.registro().estaVacio() && !fs::exists(amb.config.carpetaEjecucion + "/2_A.json"));
    }

    std::cout << "== Borrado un tick despues de terminar ==\n";
    {
        Ambiente amb("borrado", 4);
        amb.dejarProceso("X", 1, 4, 1);
        GestorPcb pcb(amb.config);
        MmuSimulada mmu(amb.config.carpetaEjecucion, amb.config.carpetaAsignacion);
        pcb.tick();
        mmu.paso();
        pcb.tick();   // tick 2: corre y termina
        PROBAR("al terminar: estado TERMINADO y el archivo todavia existe",
               pcb.registro().buscar(2) != nullptr && pcb.registro().buscar(2)->estado == Estado::TERMINADO &&
               fs::exists(amb.config.carpetaEjecucion + "/2_X.json"));
        PROBAR("el archivo dice TERMINATED",
               leerTodo(amb.config.carpetaEjecucion + "/2_X.json").find("\"TERMINATED\"") != std::string::npos);
        mmu.paso();
        pcb.tick();   // tick 3: se elimina
        PROBAR("un tick despues se elimina el archivo y el proceso",
               !fs::exists(amb.config.carpetaEjecucion + "/2_X.json") && pcb.registro().estaVacio());
        mmu.paso();
        PROBAR("la MMU libero toda la memoria (16 frames libres)", mmu.framesLibres() == 16);
    }

    std::cout << "== Memoria insuficiente: ESPERANDO / Memory Pending ==\n";
    {
        Ambiente amb("waiting", 2);
        amb.dejarProceso("Grande", 1, 40, 2);
        amb.dejarProceso("Otro", 1, 40, 2);
        GestorPcb pcb(amb.config);
        MmuSimulada mmu(amb.config.carpetaEjecucion, amb.config.carpetaAsignacion, 64, 4);
        pcb.tick();
        mmu.paso();
        pcb.tick();
        const Proceso* otro = pcb.registro().buscar(3);
        PROBAR("segundo proceso queda ESPERANDO con 'Memory Pending'",
               otro != nullptr && otro->estado == Estado::ESPERANDO && otro->descripcion == "Memory Pending");
        PROBAR("el que espera no esta en la cola de listos", pcb.colaListos().empty());
        for (int i = 0; i < 10; ++i) {
            mmu.paso();
            pcb.tick();
        }
        PROBAR("cuando el primero termina, el segundo corre y termina tambien", pcb.notificaciones().size() == 2);
    }

    std::cout << "== ZOMBIE (ticks = 0 sin TERMINATED, lo marca la MMU) ==\n";
    {
        Ambiente amb("zombie", 3);
        amb.dejarProceso("Z", 1, 8, 5);
        GestorPcb pcb(amb.config);
        MmuSimulada mmu(amb.config.carpetaEjecucion, amb.config.carpetaAsignacion);
        pcb.tick();
        mmu.paso();
        pcb.tick();

        // Hacemos lo que haria la MMU: escribir el proceso como ZOMBIE con 0 ticks
        Proceso z = *pcb.registro().buscar(2);
        z.ticksRestantes = 0;
        z.estado = Estado::ZOMBIE;
        escribirArchivo(amb.config.carpetaEjecucion + "/2_Z.json", crearJsonProcessing(z));
        pcb.tick();
        PROBAR("PCB detecta el ZOMBIE, lo recoge y notifica",
               pcb.registro().buscar(2) != nullptr && pcb.registro().buscar(2)->estado == Estado::TERMINADO &&
               !pcb.notificaciones().empty());
        mmu.paso();
        pcb.tick();
        PROBAR("y al tick siguiente lo elimina", pcb.registro().estaVacio());
    }

    std::cout << "== Cambios no permitidos de la MMU ==\n";
    {
        Ambiente amb("ilegal", 3);
        amb.dejarProceso("W", 1, 8, 5);
        GestorPcb pcb(amb.config);
        MmuSimulada mmu(amb.config.carpetaEjecucion, amb.config.carpetaAsignacion);
        pcb.tick();
        mmu.paso();
        pcb.tick();   // W queda EJECUTANDO

        // Escribimos un cambio que no esta permitido: EJECUTANDO -> NUEVO
        Proceso p = *pcb.registro().buscar(2);
        p.estado = Estado::NUEVO;
        escribirArchivo(amb.config.carpetaEjecucion + "/2_W.json", crearJsonProcessing(p));
        pcb.tick();
        PROBAR("EJECUTANDO->NUEVO escrito en el archivo se ignora",
               pcb.registro().buscar(2)->estado != Estado::NUEVO);
    }

    std::cout << "\nResultado: " << buenas << " OK, " << malas << " FAIL\n";
    fs::remove_all(CARPETA_PRUEBAS);
    return malas == 0 ? 0 : 1;
}

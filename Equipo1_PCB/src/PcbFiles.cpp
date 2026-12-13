#include "PcbFiles.h"

bool leerPcbInput(const JsonPlano& json, DatosEntrada& resultado, std::string& error) {
    DatosEntrada datos;
    std::string status;

    // Campos obligatorios
    if (!json.obtenerTexto("name", datos.nombre) || datos.nombre.empty()) {
        error = "falta \"name\"";
        return false;
    }
    if (!json.obtenerEntero("requiredMemoryMB", datos.memoriaMB)) {
        error = "falta \"requiredMemoryMB\"";
        return false;
    }
    if (!json.obtenerEntero("ticksRequired", datos.ticksRequeridos)) {
        error = "falta \"ticksRequired\"";
        return false;
    }
    if (!json.obtenerTexto("status", status)) {
        error = "falta \"status\"";
        return false;
    }

    // Campo opcional
    json.obtenerEntero("priority", datos.prioridad);

    // El PCBInput siempre debe venir con status NEW
    Estado estado;
    if (!textoAEstado(status, estado) || estado != Estado::NUEVO) {
        error = "\"status\" debe ser NEW (es \"" + status + "\")";
        return false;
    }
    if (datos.ticksRequeridos <= 0) {
        error = "\"ticksRequired\" debe ser mayor que 0";
        return false;
    }
    if (datos.memoriaMB < 0) {
        error = "\"requiredMemoryMB\" no puede ser negativo";
        return false;
    }

    resultado = datos;
    return true;
}

std::string crearJsonProcessing(const Proceso& p) {
    EscritorJson w;
    w.agregar("pid", p.pid);
    w.agregar("ppid", p.ppid);
    w.agregar("name", p.nombre);
    w.agregar("priority", p.prioridad);
    w.agregar("ticksRequired", p.ticksRequeridos);
    w.agregar("ticksRemaining", p.ticksRestantes);
    w.agregar("requiredMemoryMB", p.memoriaMB);
    w.agregar("memoryAssignedBlocks", p.bloques);
    w.agregar("status", estadoATexto(p.estado));
    w.agregar("statusDescription", p.descripcion);
    w.agregar("quantumRemaining", p.quantumRestante);
    return w.texto();
}

bool leerPcbProcessing(const JsonPlano& json, Proceso& resultado, std::string& error) {
    Proceso p;
    std::string status;

    // Campos obligatorios
    if (!json.obtenerEntero("pid", p.pid))                       { error = "falta \"pid\"";              return false; }
    if (!json.obtenerTexto("name", p.nombre))                    { error = "falta \"name\"";             return false; }
    if (!json.obtenerEntero("ticksRequired", p.ticksRequeridos)) { error = "falta \"ticksRequired\"";    return false; }
    if (!json.obtenerEntero("ticksRemaining", p.ticksRestantes)) { error = "falta \"ticksRemaining\"";   return false; }
    if (!json.obtenerEntero("requiredMemoryMB", p.memoriaMB))    { error = "falta \"requiredMemoryMB\""; return false; }
    if (!json.obtenerTexto("status", status))                    { error = "falta \"status\"";           return false; }
    if (!textoAEstado(status, p.estado)) {
        error = "status desconocido: \"" + status + "\"";
        return false;
    }

    // Campos opcionales (si no vienen, se queda el valor por defecto)
    json.obtenerEntero("ppid", p.ppid);
    json.obtenerEntero("priority", p.prioridad);
    json.obtenerEntero("quantumRemaining", p.quantumRestante);
    json.obtenerLista("memoryAssignedBlocks", p.bloques);
    if (!json.obtenerTexto("statusDescription", p.descripcion)) {
        p.descripcion = descripcionDelEstado(p.estado);
    }

    resultado = p;
    return true;
}

std::string crearJsonMmu(const Proceso& p) {
    EscritorJson w;
    w.agregar("pid", p.pid);
    w.agregar("ppid", p.ppid);
    w.agregar("name", p.nombre);
    w.agregar("priority", p.prioridad);
    w.agregar("ticksRemaining", p.ticksRestantes);
    w.agregar("requiredMemoryMB", p.memoriaMB);
    w.agregar("status", estadoATexto(p.estado));
    return w.texto();
}

std::string nombreArchivoEjecucion(const Proceso& p) {
    return std::to_string(p.pid) + "_" + p.nombre + ".json";
}

std::string nombreArchivoAsignacion(const Proceso& p) {
    return std::to_string(p.pid) + "_" + p.nombre + ".mmu.json";
}

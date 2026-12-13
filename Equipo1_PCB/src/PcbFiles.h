// PcbFiles.h - Formato de los archivos JSON que maneja el PCB (los define el profe):
//   PCBInput.json      (entra)  : lo deja el Sistema de Archivos en Ejecucion con status NEW
//   PCBProcessing.json (propio) : archivo de control del PCB en Ejecucion (la MMU tambien lo modifica)
//   MMUInput.json      (sale)   : lo que el PCB escribe en Asignacion para que la MMU asigne memoria
#ifndef PCBFILES_H
#define PCBFILES_H

#include <string>
#include "MiniJson.h"
#include "Process.h"

// ---- PCBInput.json  ->  DatosEntrada ----
// Obligatorios: name, requiredMemoryMB, ticksRequired y status = NEW.
// "priority" es opcional (Round Robin no la usa). Cualquier otro campo se ignora.
// Devuelve false y explica el problema en "error" si algo esta mal.
bool leerPcbInput(const JsonPlano& json, DatosEntrada& resultado, std::string& error);

// ---- PCBProcessing.json  <->  Proceso ----
std::string crearJsonProcessing(const Proceso& p);                                      // Proceso -> texto JSON
bool        leerPcbProcessing(const JsonPlano& json, Proceso& resultado, std::string& error);   // JSON -> Proceso

// ---- MMUInput.json ----
std::string crearJsonMmu(const Proceso& p);

// Nombres de archivo de cada proceso (el PID evita choques si la misma app se abre dos veces):
std::string nombreArchivoEjecucion(const Proceso& p);    // "<pid>_<nombre>.json"      (carpeta Ejecucion)
std::string nombreArchivoAsignacion(const Proceso& p);   // "<pid>_<nombre>.mmu.json"  (carpeta Asignacion)

#endif

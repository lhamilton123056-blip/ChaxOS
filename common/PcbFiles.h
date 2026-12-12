// PcbFiles.h - Formato de los archivos JSON que maneja el PCB (según el profesor):
//   PCBInput.json      (entra)  : lo deja el Sistema de Archivos en Ejecución con status NEW
//   PCBProcessing.json (propio) : archivo de control del PCB en Ejecución (lo MMU también modifica)
//   MMUInput.json      (sale)   : lo que el PCB escribe en Asignación para que la MMU asigne memoria
#ifndef PCBFILES_H
#define PCBFILES_H

#include <string>
#include "MiniJson.h"
#include "Process.h"

// ---- PCBInput.json -> ProcessSpec ----
// Campos obligatorios: name, requiredMemoryMB, ticksRequired y status == NEW
// (también se aceptan "processName" y "memoryRequiredMB", nombres usados en una muestra del profe).
// "priority" es opcional (Round Robin la ignora). Cualquier otro campo se ignora.
bool parsePcbInput(const FlatJson& json, ProcessSpec& out, std::string& error);

// ---- PCBProcessing.json <-> Process ----
std::string toPcbProcessingJson(const Process& p);
bool        parsePcbProcessing(const FlatJson& json, Process& out, std::string& error);

// ---- MMUInput.json ----
std::string toMmuInputJson(const Process& p);

// Nombres de archivo por proceso (el PID evita choques si la misma app se ejecuta dos veces).
std::string executionFileName(const Process& p);   // "<pid>_<nombre>.json"       (carpeta Ejecución)
std::string allocationFileName(const Process& p);  // "<pid>_<nombre>.mmu.json"   (carpeta Asignación)

#endif

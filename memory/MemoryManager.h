#ifndef MEMORY_MANAGER_H
#define MEMORY_MANAGER_H

#include <cstddef>
#include <deque>
#include <iostream>
#include <ostream>
#include <string>
#include <unordered_map>
#include <vector>

struct MemoryConfig {
    std::size_t ramBytes = 256;      // RAM total en bytes
    std::size_t pageSize = 64;       // Tamano de pagina (y de frame) en bytes
    std::size_t swapCapacity = 8;    // Capacidad maxima en cantidad de paginas/slots en swap
};

struct Frame {
    int id = -1;                     // Numero de marco (0 .. numFrames - 1)
    bool libre = true;               // true = libre, false = ocupado
    int pid = -1;                    // ID del proceso que ocupa el marco (-1 si libre)
    int pageNumber = -1;             // Numero de pagina virtual alojada (-1 si libre)
};

struct PageEntry {
    bool enRam = false;              // Bit de presencia en RAM
    int frameId = -1;                // Indice del marco si esta en RAM
    bool enSwap = false;             // true si esta respaldada/alojada en swap
    int swapSlot = -1;               // Indice de ranura en swap si esta en swap
};

struct SwapSlot {
    bool ocupado = false;
    int pid = -1;
    int pageNumber = -1;
};

struct ResidentPageRef {
    int pid = -1;
    int pageNumber = -1;
};

class MemoryManager {
public:
    explicit MemoryManager(const MemoryConfig& cfg);

    // Salida de los mensajes ([ALLOC], [FREE], [SWAP]...). Por defecto std::cout; nullptr = silencio.
    void setOutput(std::ostream* out);

    // Consultas usadas por la MMU (ver memory/Mmu.h)
    std::size_t totalFrames() const { return numFrames_; }
    std::size_t freeFrames() const;
    std::vector<int> framesOf(int pid) const;   // marcos (RAM) que ocupa el proceso, ascendentes

    // Paso 3: redondeo hacia arriba de bytes a paginas
    std::size_t calcularPaginas(std::size_t bytesSolicitados) const;
    std::size_t calcularDesperdicioInterno(std::size_t bytesSolicitados) const;

    // Paso 4, 5 y 6: asignacion con First Fit, acceso/carga y swapping (FIFO)
    bool allocateProcess(int pid, std::size_t bytesSolicitados);
    bool accessPage(int pid, int pageNumber);
    bool isResident(int pid, int pageNumber) const;

    // Paso 7: liberacion, consulta y visualizacion
    void liberarProceso(int pid);
    void consultarEstado() const;
    void printMemoryMap() const;

private:
    MemoryConfig config_;
    std::ostream* out_ = &std::cout;
    std::ostream null_{nullptr};               // descarta mensajes cuando setOutput(nullptr)
    std::size_t numFrames_ = 0;
    std::vector<Frame> frames_;
    std::vector<SwapSlot> swap_;

    // Tabla de paginas por proceso: pid -> (pageNumber -> PageEntry)
    std::unordered_map<int, std::unordered_map<int, PageEntry>> pageTables_;

    // Politica de reemplazo adicional a First Fit: FIFO sobre paginas residentes en RAM
    std::deque<ResidentPageRef> fifoQueue_;

    // Helpers internos
    int findFirstFitFrame() const;
    int findFreeSwapSlot() const;
    bool desalojarPaginaFIFO();
    bool cargarPaginaEnRam(int pid, int pageNumber, bool desdeSwap);
    void removeFromFifo(int pid, int pageNumber);
};

#endif
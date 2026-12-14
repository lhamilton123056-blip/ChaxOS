#include "MemoryManager.h"
#include <iostream>

MemoryManager::MemoryManager(const MemoryConfig& cfg)
    : config_(cfg) {
    if (config_.pageSize == 0) {
        config_.pageSize = 1;
    }
    numFrames_ = config_.ramBytes / config_.pageSize;
    frames_.resize(numFrames_);
    for (std::size_t i = 0; i < numFrames_; ++i) {
        frames_[i].id = static_cast<int>(i);
        frames_[i].libre = true;
        frames_[i].pid = -1;
        frames_[i].pageNumber = -1;
    }
    swap_.resize(config_.swapCapacity);
}

std::size_t MemoryManager::calcularPaginas(std::size_t bytesSolicitados) const {
    if (bytesSolicitados == 0) return 0;
    return (bytesSolicitados + config_.pageSize - 1) / config_.pageSize;
}

std::size_t MemoryManager::calcularDesperdicioInterno(std::size_t bytesSolicitados) const {
    if (bytesSolicitados == 0) return 0;
    std::size_t residuo = bytesSolicitados % config_.pageSize;
    return (residuo == 0) ? 0 : (config_.pageSize - residuo);
}

int MemoryManager::findFirstFitFrame() const {
    // First Fit: recorre desde el marco 0 hasta el final y devuelve el primer marco libre
    for (std::size_t i = 0; i < frames_.size(); ++i) {
        if (frames_[i].libre) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int MemoryManager::findFreeSwapSlot() const {
    for (std::size_t i = 0; i < swap_.size(); ++i) {
        if (!swap_[i].ocupado) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void MemoryManager::removeFromFifo(int pid, int pageNumber) {
    for (auto it = fifoQueue_.begin(); it != fifoQueue_.end(); ++it) {
        if (it->pid == pid && it->pageNumber == pageNumber) {
            fifoQueue_.erase(it);
            break;
        }
    }
}

bool MemoryManager::desalojarPaginaFIFO() {
    if (fifoQueue_.empty()) {
        return false;
    }

    int slotLibre = findFreeSwapSlot();
    if (slotLibre == -1) {
        // Swap lleno: fallo controlado sin corromper datos
        return false;
    }

    ResidentPageRef victima = fifoQueue_.front();
    fifoQueue_.pop_front();

    PageEntry& entradaVictima = pageTables_[victima.pid][victima.pageNumber];
    int frameVictima = entradaVictima.frameId;

    // Guardar metadata en swap
    swap_[slotLibre].ocupado = true;
    swap_[slotLibre].pid = victima.pid;
    swap_[slotLibre].pageNumber = victima.pageNumber;

    // Actualizar tabla de paginas de la victima
    entradaVictima.enRam = false;
    entradaVictima.frameId = -1;
    entradaVictima.enSwap = true;
    entradaVictima.swapSlot = slotLibre;

    // Liberar el marco en RAM
    if (frameVictima >= 0 && static_cast<std::size_t>(frameVictima) < frames_.size()) {
        frames_[frameVictima].libre = true;
        frames_[frameVictima].pid = -1;
        frames_[frameVictima].pageNumber = -1;
    }

    std::cout << "[SWAP OUT] Pagina " << victima.pageNumber
              << " del PID " << victima.pid
              << " movida al slot de swap " << slotLibre << "\n";
    return true;
}

bool MemoryManager::cargarPaginaEnRam(int pid, int pageNumber, bool desdeSwap) {
    int frameIdx = findFirstFitFrame();
    if (frameIdx == -1) {
        if (!desalojarPaginaFIFO()) {
            return false;
        }
        frameIdx = findFirstFitFrame();
        if (frameIdx == -1) {
            return false;
        }
    }

    PageEntry& entrada = pageTables_[pid][pageNumber];

    if (desdeSwap && entrada.enSwap && entrada.swapSlot >= 0) {
        std::cout << "[SWAP IN] Restaurando pagina " << pageNumber
                  << " del PID " << pid
                  << " desde slot de swap " << entrada.swapSlot << "\n";
        swap_[entrada.swapSlot].ocupado = false;
        swap_[entrada.swapSlot].pid = -1;
        swap_[entrada.swapSlot].pageNumber = -1;
        entrada.enSwap = false;
        entrada.swapSlot = -1;
    }

    frames_[frameIdx].libre = false;
    frames_[frameIdx].pid = pid;
    frames_[frameIdx].pageNumber = pageNumber;

    entrada.enRam = true;
    entrada.frameId = frameIdx;

    fifoQueue_.push_back({pid, pageNumber});
    return true;
}

bool MemoryManager::allocateProcess(int pid, std::size_t bytesSolicitados) {
    std::size_t paginasNecesarias = calcularPaginas(bytesSolicitados);
    if (paginasNecesarias == 0) {
        return false;
    }

    std::size_t libresRam = 0;
    for (const auto& f : frames_) {
        if (f.libre) ++libresRam;
    }
    std::size_t libresSwap = 0;
    for (const auto& s : swap_) {
        if (!s.ocupado) ++libresSwap;
    }

    if (paginasNecesarias > libresRam + libresSwap) {
        std::cout << "[ERROR] Capacidad insuficiente (RAM + Swap) para PID " << pid << "\n";
        return false;
    }

    for (std::size_t p = 0; p < paginasNecesarias; ++p) {
        if (!cargarPaginaEnRam(pid, static_cast<int>(p), false)) {
            liberarProceso(pid);
            return false;
        }
    }

    std::cout << "[ALLOC] PID " << pid << " asignado (" << paginasNecesarias
              << " paginas, desperdicio interno: "
              << calcularDesperdicioInterno(bytesSolicitados) << " bytes)\n";
    return true;
}

bool MemoryManager::accessPage(int pid, int pageNumber) {
    auto itProc = pageTables_.find(pid);
    if (itProc == pageTables_.end()) return false;

    auto itPage = itProc->second.find(pageNumber);
    if (itPage == itProc->second.end()) return false;

    PageEntry& entrada = itPage->second;
    if (entrada.enRam) {
        return true;
    }

    if (entrada.enSwap) {
        return cargarPaginaEnRam(pid, pageNumber, true);
    }

    return false;
}

void MemoryManager::liberarProceso(int pid) {
    for (auto& f : frames_) {
        if (!f.libre && f.pid == pid) {
            removeFromFifo(pid, f.pageNumber);
            f.libre = true;
            f.pid = -1;
            f.pageNumber = -1;
        }
    }

    for (auto& s : swap_) {
        if (s.ocupado && s.pid == pid) {
            s.ocupado = false;
            s.pid = -1;
            s.pageNumber = -1;
        }
    }

    pageTables_.erase(pid);
    std::cout << "[FREE] Memoria y swap liberados para PID " << pid << "\n";
}

bool MemoryManager::isResident(int pid, int pageNumber) const {
    auto itProc = pageTables_.find(pid);
    if (itProc == pageTables_.end()) return false;

    auto itPage = itProc->second.find(pageNumber);
    if (itPage == itProc->second.end()) return false;

    return itPage->second.enRam;
}

void MemoryManager::consultarEstado() const {
    std::size_t ocupados = 0;
    for (const auto& f : frames_) {
        if (!f.libre) ++ocupados;
    }

    std::size_t enSwap = 0;
    for (const auto& s : swap_) {
        if (s.ocupado) ++enSwap;
    }

    std::cout << "[ESTADO] RAM: " << ocupados << "/" << numFrames_
              << " frames ocupados | Swap: " << enSwap << "/" << swap_.size()
              << " slots ocupados\n";
}

void MemoryManager::printMemoryMap() const {
    std::cout << "=== Mapa de RAM (First Fit) ===\n";
    for (const auto& f : frames_) {
        std::cout << "Frame " << f.id << ": ";
        if (f.libre) {
            std::cout << "LIBRE\n";
        } else {
            std::cout << "OCUPADO (PID=" << f.pid << ", Pag=" << f.pageNumber << ")\n";
        }
    }

    std::cout << "=== Area de Swap ===\n";
    for (std::size_t i = 0; i < swap_.size(); ++i) {
        std::cout << "Slot " << i << ": ";
        if (!swap_[i].ocupado) {
            std::cout << "LIBRE\n";
        } else {
            std::cout << "OCUPADO (PID=" << swap_[i].pid << ", Pag=" << swap_[i].pageNumber << ")\n";
        }
    }
}

// Devuelve los ids de los marcos de RAM que ocupa un proceso (las paginas que estan en swap no cuentan).
std::vector<int> MemoryManager::marcosDeProceso(int pid) const {
    std::vector<int> resultado;
    for (const auto& f : frames_) {
        if (!f.libre && f.pid == pid) {
            resultado.push_back(f.id);
        }
    }
    return resultado;
}

std::size_t MemoryManager::framesLibres() const {
    std::size_t libres = 0;
    for (const auto& f : frames_) {
        if (f.libre) ++libres;
    }
    return libres;
}

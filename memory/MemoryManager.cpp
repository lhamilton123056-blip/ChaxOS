#include "MemoryManager.h"
#include <algorithm>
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

void MemoryManager::setOutput(std::ostream* out) { out_ = out ? out : &null_; }

std::size_t MemoryManager::freeFrames() const {
    std::size_t n = 0;
    for (const auto& f : frames_) if (f.libre) ++n;
    return n;
}

std::vector<int> MemoryManager::framesOf(int pid) const {
    std::vector<int> ids;
    for (const auto& f : frames_) if (!f.libre && f.pid == pid) ids.push_back(f.id);
    return ids;   // ya en orden ascendente de marco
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

    *out_ << "[SWAP OUT] Pagina " << victima.pageNumber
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
        *out_ << "[SWAP IN] Restaurando pagina " << pageNumber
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
        *out_ << "[ERROR] Capacidad insuficiente (RAM + Swap) para PID " << pid << "\n";
        return false;
    }

    for (std::size_t p = 0; p < paginasNecesarias; ++p) {
        if (!cargarPaginaEnRam(pid, static_cast<int>(p), false)) {
            liberarProceso(pid);
            return false;
        }
    }

    *out_ << "[ALLOC] PID " << pid << " asignado (" << paginasNecesarias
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
    *out_ << "[FREE] Memoria y swap liberados para PID " << pid << "\n";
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

    *out_ << "[ESTADO] RAM: " << ocupados << "/" << numFrames_
              << " frames ocupados | Swap: " << enSwap << "/" << swap_.size()
              << " slots ocupados\n";
}

void MemoryManager::printMemoryMap() const {
    *out_ << "=== Mapa de RAM (First Fit) ===\n";
    for (const auto& f : frames_) {
        *out_ << "Frame " << f.id << ": ";
        if (f.libre) {
            *out_ << "LIBRE\n";
        } else {
            *out_ << "OCUPADO (PID=" << f.pid << ", Pag=" << f.pageNumber << ")\n";
        }
    }

    *out_ << "=== Area de Swap ===\n";
    for (std::size_t i = 0; i < swap_.size(); ++i) {
        *out_ << "Slot " << i << ": ";
        if (!swap_[i].ocupado) {
            *out_ << "LIBRE\n";
        } else {
            *out_ << "OCUPADO (PID=" << swap_[i].pid << ", Pag=" << swap_[i].pageNumber << ")\n";
        }
    }
}
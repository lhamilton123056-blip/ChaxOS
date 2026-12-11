#include "../MemoryManager.h"
#include <cassert>
#include <iostream>

int main() {
    // Configuracion de prueba: 256 bytes RAM, paginas de 64 bytes (4 frames), swap de 4 slots
    MemoryConfig cfg{256, 64, 4};
    MemoryManager mm(cfg);

    // 1. Redondeo hacia arriba (150 bytes -> 3 paginas de 64 bytes) y First Fit en frames libres
    assert(mm.calcularPaginas(150) == 3);
    assert(mm.allocateProcess(1, 150) == true);
    assert(mm.isResident(1, 0) == true);
    assert(mm.isResident(1, 2) == true);
    mm.printMemoryMap();

    // 2. Activar swapping cuando RAM se llena (PID 2 pide 128 bytes = 2 paginas; solo queda 1 frame libre)
    assert(mm.allocateProcess(2, 128) == true);
    // La pagina 0 del PID 1 debio salir a swap por FIFO
    assert(mm.isResident(1, 0) == false);
    assert(mm.isResident(2, 1) == true);
    mm.printMemoryMap();

    // 3. Cargar pagina desde swap (accessPage sobre pagina 0 de PID 1)
    assert(mm.accessPage(1, 0) == true);
    assert(mm.isResident(1, 0) == true);
    mm.consultarEstado();

    // 4. Error controlado cuando RAM + Swap estan llenos
    assert(mm.allocateProcess(3, 512) == false);

    // 5. Liberar proceso y comprobar que frames y swap quedan libres
    mm.liberarProceso(1);
    mm.liberarProceso(2);
    mm.consultarEstado();
    mm.printMemoryMap();

    std::cout << "Todas las pruebas de memoria pasaron correctamente.\n";
    return 0;
}
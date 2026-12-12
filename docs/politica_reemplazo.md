# Política de reemplazo de páginas

**No se usa en el flujo actual.** El *Flujo General de Proyecto* dice que, si no hay memoria suficiente, el proceso pasa a `WAITING` con "Memory Pending" y la MMU lo reintenta cuando otro libera memoria. No habla de swapping ni de reemplazo de páginas, así que la MMU (`memory/Mmu`) trabaja solo con RAM y crea `MemoryManager` con `swapCapacity = 0`.

`MemoryManager` conserva el swapping con reemplazo **FIFO** de la versión anterior (se prueba en `memory/tests/test_memory.cpp`), por si el profe lo pide después.

Limitación conocida de ese código: con la RAM **y** el swap llenos a la vez, `accessPage()` no puede traer una página de vuelta (necesita un slot libre para desalojar otra antes de liberar el suyo). No afecta al flujo actual.

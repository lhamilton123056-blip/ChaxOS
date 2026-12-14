# Política de reemplazo de páginas

(Resumen tomado de `memory/README.md` y `memory/MemoryManager`; el equipo de memoria debe confirmarlo.)

- **Paginación:** la memoria se divide en páginas del mismo tamaño que los marcos de RAM. Un proceso necesita `ceil(bytes / tamaño de página)` páginas.
- **Elección de marco: First Fit.** Una página nueva va al primer marco libre que se encuentre.
- **Reemplazo: FIFO.** Si la RAM está llena, sale al swap la página que lleva más tiempo en RAM.
- **Swap:** tiene capacidad limitada (`swapPaginas`). Un proceso solo se acepta si sus páginas caben en la RAM libre más el swap libre. Si no, queda en espera ("Memory Pending") y se reintenta cada tick.
- **Liberación:** cuando el proceso pasa a TERMINATED o ZOMBIE se liberan sus páginas de RAM y de swap de inmediato.

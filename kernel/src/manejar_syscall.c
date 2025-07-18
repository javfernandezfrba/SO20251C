#include "manejar_syscall.h"

void manejar_syscall(Pcb* pcb, Cod_operacion operacion) {
    log_debug(logger, "Recibida syscall %d para PID %d", operacion, pcb->pid);
    switch (operacion) {
        case IO:
            manejar_io_syscall(pcb);
            break;
        case DUMP_MEMORY:
            manejar_dump_memory(pcb);
            break;
        default:
            log_error(logger, "Syscall desconocida para PID %d", pcb->pid);
            manejar_exit(pcb);
            break;
    }
}

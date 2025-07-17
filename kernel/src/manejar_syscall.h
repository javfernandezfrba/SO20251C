#ifndef MANEJAR_SYSCALL_H
#define MANEJAR_SYSCALL_H

#include "kernel.h"
#include "utils/serialization.h"
#include "utils/sockets.h"

void manejar_syscall(Pcb* pcb, Cod_operacion operacion);

#endif
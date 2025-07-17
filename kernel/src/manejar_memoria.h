#ifndef MANEJAR_MEMORIA_H_
#define MANEJAR_MEMORIA_H_

#include "kernel.h"
#include "utils/serialization.h"
#include "utils/sockets.h"

void enviar_dump_memory(int socket_memoria, int pid);
void manejar_dump_memory(Pcb* proceso);

#endif
#ifndef PMP_H
#define PMP_H

#include "kernel.h"

void manejar_bloqueo(Pcb* pcb);
void* timer_bloqueo(void* arg);
void suspender_proceso(Pcb* pcb);
void enviar_suspension_a_memoria(int socket, int pid);

#endif

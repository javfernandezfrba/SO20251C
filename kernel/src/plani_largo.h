#ifndef PLANI_LARGO_H_
#define PLANI_LARGO_H_

#include "kernel.h"

void* planificador_largo_plazo(void*);
bool solicitar_espacio_memoria(Pcb* proceso);
void pasar_a_ready(Pcb* proceso);
void manejar_exit(Pcb* proceso);
void enviar_finalizar_a_memoria(int socket, int pid);
void loguear_metricas_exit(Pcb* pcb);
void destruir_pcb(Pcb* pcb);
void intentar_admitir_procesos();
void cambiar_estado(Pcb* pcb, T_estado nuevo_estado);

#endif

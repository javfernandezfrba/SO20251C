#ifndef MANEJAR_CPU_H_
#define MANEJAR_CPU_H_

#include "kernel.h"
#include "utils/serialization.h"

void* recepcion_cpu(void*);
void* escucha_operacion(void*);

void manejar_init_proc(t_paquete* paquete);
void manejar_exit(t_paquete* paquete);
void manejar_dump_memory(t_paquete* paquete);

int generar_pid();



#endif

#ifndef MANEJAR_IO_H_
#define MANEJAR_IO_H_

#include "kernel.h"
#include "utils/serialization.h"


void* recepcion_io(void*);
void* ejecucion_io(void*);
void manejar_io(t_paquete* paquete);

#endif

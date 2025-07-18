#ifndef EJECUTAR_H_
#define EJECUTAR_H_

#include "cpu.h"

void ejecutar_write(calculo_dir_t* direccion_log, char* datos);
void ejecutar_read(calculo_dir_t* direccion_log, int32_t tamanio);
void pedir_io(char* nombre_disp, long tiempo, int32_t program_counter);
void desalojar_estructuras();

#endif
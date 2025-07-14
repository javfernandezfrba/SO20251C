#ifndef MMU_H
#define MMU_H

#include "cpu.h"

typedef struct{
    int32_t nro_pagina;
    int32_t* entrada_tabla;
    int32_t offset; 
} calculo_dir_t;

calculo_dir_t* calcular_direccion(int32_t direccion_logica);

#endif
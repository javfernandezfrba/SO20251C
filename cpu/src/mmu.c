#include "mmu.h"
#include "math.h"

calculo_dir_t* calcular_direccion(int32_t direccion_logica){
    calculo_dir_t* direccion = malloc(sizeof(calculo_dir_t));
    
    direccion->nro_pagina = direccion_logica/info_memoria->tamanio_pag;
    
    for(i=0; i<info_memoria->cant_niveles; i++){
        direccion->entrada_tabla[i] = (direccion->nro_pagina/pow(info_memoria->cant_entradas_pag, (info_memoria->cant_niveles-1)))%info_memoria->cant_entradas_pag;
    }

    direccion->offset = direccion_logica % info_memoria->tamanio_pag;

    return direccion;
}
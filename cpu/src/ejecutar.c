#include "ejecutar.h"
#include "math.h"

void ejecutar_write(calculo_dir_t* direccion_log, char* datos, t_request_get_instruction* pedido_instruccion, info_memoria_t* info_memoria){
    int32_t cantidad_paginas = (int32_t)ceil((direccion_log->offset+strlen(datos))/info_memoria->tamanio_pag);

    for(int32_t i=0; i<cantidad_paginas; i++){
        if(ENTRADAS_CACHE>0){
             if(cantidad_paginas==1){
                char* contenido_frame = string_substring_from(datos, i*info_memoria->tamanio_pag);
                escribir_cache(direccion_log->nro_pagina+i,direccion_log->offset, contenido_frame);
                log_info(logger, "PID: %d - Acción: ESCRIBIR - Valor: %s", pedido_instruccion->pid, contenido_frame);
                free(contenido_frame);
            }else if(i==0){
                char* contenido_frame = string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1-direccion_log->offset);
                escribir_cache(direccion_log->nro_pagina+i,direccion_log->offset, contenido_frame);
                log_info(logger, "PID: %d - Acción: ESCRIBIR - Valor: %s", pedido_instruccion->pid, contenido_frame);
                free(contenido_frame);
            } else if (i==(cantidad_paginas-1)){
                char* contenido_frame = string_substring_from(datos, i*info_memoria->tamanio_pag);
                escribir_cache(direccion_log->nro_pagina+i,0, contenido_frame);
                log_info(logger, "PID: %d - Acción: ESCRIBIR - Valor: %s", pedido_instruccion->pid, contenido_frame);
                free(contenido_frame);
            }else {
                char* contenido_frame = string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1);
                escribir_cache(direccion_log->nro_pagina+i,0, contenido_frame);
                log_info(logger, "PID: %d - Acción: ESCRIBIR - Valor: %s", pedido_instruccion->pid, contenido_frame);
                free(contenido_frame);
            }
        } else{
            if(cantidad_paginas==1){
                char* contenido_frame = string_substring_from(datos, i*info_memoria->tamanio_pag);
                int32_t frame = obtener_marco(direccion_log->nro_pagina+i);
                int32_t dir_fisica = frame + direccion_log->offset;
                escribir_memoria(dir_fisica, string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1-direccion_log->offset));
                log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, dir_fisica, contenido_frame);
                free(contenido_frame);
            }else if(i==0){
                char* contenido_frame = string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1-direccion_log->offset);
                int32_t frame = obtener_marco(direccion_log->nro_pagina+i);
                int32_t dir_fisica = frame + direccion_log->offset;
                escribir_memoria(dir_fisica, string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1-direccion_log->offset));
                log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, dir_fisica, contenido_frame);
                free(contenido_frame);
            } else if (i==(cantidad_paginas-1)) {
                char* contenido_frame = string_substring_from(datos, i*info_memoria->tamanio_pag);
                int32_t frame = obtener_marco(direccion_log->nro_pagina+i);
                escribir_memoria(frame, string_substring_from(datos, i*info_memoria->tamanio_pag));
                log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, frame, contenido_frame);
                free(contenido_frame);
            } else {
                char* contenido_frame = string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1);
                int32_t frame = obtener_marco(direccion_log->nro_pagina+i);
                escribir_memoria(frame, string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1));
                log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, frame, contenido_frame);
                free(contenido_frame);
            }
        }
            
        }
    
}

void ejecutar_read(calculo_dir_t* direccion_log, int32_t tamanio, t_request_get_instruction* pedido_instruccion, info_memoria_t* info_memoria){
    int32_t cant_paginas = (int32_t)ceil(tamanio/info_memoria->tamanio_pag);

    for(int32_t i=0; i<cant_paginas; i++){
        if(ENTRADAS_CACHE>0){
            if(cant_paginas==1){
                char* contenido_frame = leer_cache(direccion_log->nro_pagina+i, direccion_log->offset, tamanio-1);
                log_info(logger, "PID: %d - Acción: LEER - Valor: %s", pedido_instruccion->pid, contenido_frame);
                free(contenido_frame);
            }else if(i==0){
                char* contenido_frame = leer_cache(direccion_log->nro_pagina+i, direccion_log->offset, info_memoria->tamanio_pag-1);
                log_info(logger, "PID: %d - Acción: LEER - Valor: %s", pedido_instruccion->pid, contenido_frame);
                free(contenido_frame);
            }else if(i==(cant_paginas-1)){
                char* contenido_frame = leer_cache(direccion_log->nro_pagina+i,0, tamanio-1-direccion_log->offset);
                log_info(logger, "PID: %d - Acción: LEER - Valor: %s", pedido_instruccion->pid, contenido_frame);
                free(contenido_frame);
            } else {
                char* contenido_frame = leer_cache(direccion_log->nro_pagina+i,0,info_memoria->tamanio_pag);
                log_info(logger, "PID: %d - Acción: LEER - Valor: %s", pedido_instruccion->pid, contenido_frame);
                free(contenido_frame);
            }
            
        } else {
            if(cant_paginas==1){
                int32_t frame = obtener_marco(direccion_log->nro_pagina+i);
                int32_t dir_fisica = frame + direccion_log->offset;
                char* contenido_frame = leer_memoria(dir_fisica, tamanio-1);
                log_info(logger, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, dir_fisica, contenido_frame);
                free(contenido_frame);
            }else if(i==0){
                int32_t frame = obtener_marco(direccion_log->nro_pagina+i);
                int32_t dir_fisica = frame + direccion_log->offset;
                char* contenido_frame = leer_memoria(dir_fisica, info_memoria->tamanio_pag-direccion_log->offset);
                log_info(logger, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, dir_fisica, contenido_frame);
                free(contenido_frame);
            }else if(i==(cant_paginas-1)){
                int32_t dir_fisica = obtener_marco(direccion_log->nro_pagina+i);
                char* contenido_frame = leer_memoria(dir_fisica, tamanio-1);
                log_info(logger, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, dir_fisica, contenido_frame);
                free(contenido_frame);
            } else {
                int32_t dir_fisica = obtener_marco(direccion_log->nro_pagina+i);
                char* contenido_frame = leer_memoria(dir_fisica, info_memoria->tamanio_pag);
                log_info(logger, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, dir_fisica, contenido_frame);
                free(contenido_frame);
            }
        }
    }

}

void pedir_io(char* nombre_disp, long tiempo, int32_t program_counter){
    T_pedido_io* io = malloc(sizeof(T_pedido_io));

    io->nombre_io= string_duplicate(nombre_disp);
    io->tiempo_io= tiempo;
    io->pc= program_counter;

    enviar_pedido_io(sock_disp, io);

    free(io->nombre_io);
    free(io);
}

void desalojar_estructuras(){
    if(ENTRADAS_CACHE>0){
        
        for(int32_t i=0; i<list_size(CACHE->entradas); i++ ){
            Entrada_cache_t* entrada = list_get(CACHE->entradas, i);
            
            if(entrada->bit_modificado==1){
                actualizar_pagina(entrada);
            }

            free(entrada->contenido);
            free(entrada);
        }

    }

    if (ENTRADAS_TLB>0){
        for (size_t i = 0; i < list_size(TLB->entradas); i++){
            Entrada_tlb_t* entrada = list_get(TLB->entradas, i);
            free(entrada);
        }
        
    }
    
    free(pedido_instruccion);
}
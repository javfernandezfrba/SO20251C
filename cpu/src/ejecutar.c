#include "ejecutar.h"
#include "math.h"

void ejecutar_write(calculo_dir_t direccion_log, char* datos){
    int32_t cantidad_paginas = (int32_t)ceil((direccion_log->offset+strlen(datos))/info_memoria->tamanio_pag);

    for(int32_t i=0; i<cantidad_paginas; i++){
        if(ENTRADAS_CACHE>0){
             if(i==0){
                    char* contenido_frame = string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1-direccion_log->offset);
                    escribir_cache(direccion_log->nro_pagina,direccion_log->offset, contenido_frame);
                    int32_t frame = obtener_marco(direccion_log->nro_pagina);
                    int32_t dir_fisica = frame + direccion_log->offset;
                    log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, dir_fisica, contenido_frame);
                } else if (i==(cantidad_paginas-1)){
                    char* contenido_frame = string_substring_from(datos, i*info_memoria->tamanio_pag);
                    escribir_cache(direccion_log->nro_pagina,0, contenido_frame);
                    int32_t frame = obtener_marco(direccion_log->nro_pagina);
                    log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, frame, contenido_frame);
                }else {
                    char* contenido_frame = string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1);
                    escribir_cache(direccion_log->nro_pagina,0, contenido_frame);
                    int32_t frame = obtener_marco(direccion_log->nro_pagina);
                    log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, frame, contenido_frame);
                }
            } else{
                if(i==0){
                    char* contenido_frame = string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1-direccion_log->offset);
                    int32_t frame = obtener_marco(direccion_log->nro_pagina);
                    int32_t dir_fisica = frame + direccion_log->offset;
                    escribir_memoria(dir_fisica, string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1-direccion_log->offset));
                    log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, dir_fisica, contenido_frame);
                } else if (i==(cantidad_paginas-1)) {
                    char* contenido_frame = string_substring_from(datos, i*info_memoria->tamanio_pag);
                    int32_t frame = obtener_marco(direccion_log->nro_pagina);
                    escribir_memoria(frame, string_substring_from(datos, i*info_memoria->tamanio_pag));
                    log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, frame, contenido_frame);
                } else {
                    char* contenido_frame = string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1);
                    int32_t frame = obtener_marco(direccion_log->nro_pagina);
                    escribir_memoria(frame, string_substring(datos, i*info_memoria->tamanio_pag, info_memoria->tamanio_pag-1));
                    log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pedido_instruccion->pid, frame, contenido_frame);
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
}
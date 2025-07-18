#include "mmu.h"
#include "math.h"

calculo_dir_t* calcular_direccion(int32_t direccion_logica){
    calculo_dir_t* direccion = malloc(sizeof(calculo_dir_t));
    
    direccion->nro_pagina = direccion_logica/info_memoria->tamanio_pag;
    
    direccion->entrada_tabla = calcular_entradas_por_tabla(direccion->nro_pagina);

    direccion->offset = direccion_logica % info_memoria->tamanio_pag;

    return direccion;
}

int32_t* calcular_entradas_por_tabla(int32_t nro_pagina){
    int32_t* array = malloc(info_memoria->cant_niveles*sizeof(int32_t));
    for(int32_t i=0; i<info_memoria->cant_niveles; i++){
        array[i] = (nro_pagina/(int32_t)pow(info_memoria->cant_entradas_pag, (info_memoria->cant_niveles-1)))%info_memoria->cant_entradas_pag;
    }
    return array;
}

void escribir_memoria(int32_t dir_fisica, char* contenido){
    t_request_write* pedido_escritura = malloc(sizeof(t_request_write));
    pedido_escritura->dir_fisica=dir_fisica;
    pedido_escritura->pid= pedido_instruccion->pid;
    pedido_escritura->valor= contenido;

    enviar_request_write(sock_mem, pedido_escritura);

    t_paquete* paquete = recibir_paquete(sock_mem);

    t_response_write* respuesta = deserializar_response_write(paquete->buffer);

    destruir_paquete(paquete);
    free(pedido_escritura->valor);
    free(pedido_escritura);
    free(respuesta);
}

char* leer_memoria(int32_t dir_fisica, int32_t tamanio){
    t_request_read* pedido_lectura = malloc(sizeof(t_request_read));
    pedido_lectura->dir_fisica= dir_fisica;
    pedido_lectura->pid=pedido_instruccion->pid;
    pedido_lectura->tamanio= tamanio;

    enviar_request_read(sock_mem, pedido_lectura);

    t_paquete* paquete = recibir_paquete(sock_mem);

    t_response_read* lectura = deserializar_response_read(paquete->buffer);

    char* valor_leido = lectura->valor;

    free(pedido_lectura);
    free(lectura);
    destruir_paquete(paquete);

    return valor_leido;
}

char* leer_cache(int32_t nro_pagina, int32_t offset ,int32_t tamanio){
    Entrada_cache_t* entrada = devolver_entrada(nro_pagina);
    if(entrada!=NULL){
        log_info(logger, "PID: %d - Cache Hit - Pagina: %d", pedido_instruccion->pid, nro_pagina);
        entrada->bit_uso=1;
        return valor_leido(entrada->contenido, offset, tamanio);
    } else {
        agregar_pagina_cache(nro_pagina);
        log_info(logger, "PID: %d - Cache Hit - Pagina: %d", pedido_instruccion->pid, nro_pagina);
        entrada->bit_uso=1;
        return valor_leido(entrada->contenido, offset, tamanio);
    }
}

char* valor_leido(char* contenido, int32_t offset ,int32_t tamanio){
    char* lectura = malloc(sizeof(tamanio));
    for(int32_t i=offset; i<tamanio; i++){
        lectura[i]=contenido[i];
    }
    return lectura;
}

void escribir_cache(int32_t nro_pagina, int32_t offset, char* contenido){
    Entrada_cache_t* entrada = devolver_entrada(nro_pagina);
    if(entrada!=NULL){
        log_info(logger, "PID: %d - Cache Hit - Pagina: %d", pedido_instruccion->pid, nro_pagina);
        escribir_desde(entrada->contenido, contenido, offset);
        entrada->bit_modificado=1;
        entrada->bit_uso=1;
        free(contenido);
    } else {
        log_info(logger, "PID: %d - Cache Miss - Pagina: %d", pedido_instruccion->pid, nro_pagina);
        agregar_pagina_cache(nro_pagina);
        escribir_desde(entrada->contenido, contenido, offset);
        entrada->bit_modificado=1;
        entrada->bit_uso=1;
        free(contenido);
    }
}

void escribir_desde(char* original, char* agregado, int32_t offset) {
    int32_t len = strlen(agregado);
    for (int32_t i = 0; i < len; i++) {
        original[i + offset] = agregado[i];
    }
}

Entrada_cache_t* devolver_entrada(int32_t nro_pagina){
    bool esta_entrada_cache(void* entrada_void){
        Entrada_cache_t* entrada = (Entrada_cache_t*) entrada_void;
        return (entrada->pagina==nro_pagina);
    }
    return list_find(CACHE->entradas, esta_entrada_cache);
}

void agregar_pagina_cache(int32_t nro_pagina){
    Entrada_cache_t* entrada = malloc(sizeof(Entrada_cache_t));
    entrada->pagina = nro_pagina;
    entrada->contenido = obtener_contenido_pagina(nro_pagina);

    if(list_size(CACHE->entradas)<ENTRADAS_CACHE){
        list_add(CACHE->entradas, entrada);
        log_info(logger, "PID: %d - Cache Add - Pagina: %d", pedido_instruccion->pid, nro_pagina);
    } else {
        reemplazar_entrada_cache(entrada);
        log_info(logger, "PID: %d - Cache Add - Pagina: %d", pedido_instruccion->pid, nro_pagina);
    }
}

void reemplazar_entrada_cache (Entrada_cache_t* nuevo){
    switch(modo_cache){
        case CLOCK:
            for(int32_t j = 0; j<2; j++){
                for(int32_t i=0; i<ENTRADAS_CACHE; i++){
                Entrada_cache_t* posible_reemplazo = list_get(CACHE->entradas, CACHE->puntero);
                if(posible_reemplazo->bit_uso==0){
                    list_add_in_index(CACHE->entradas, CACHE->puntero, nuevo);
                    if(posible_reemplazo->bit_modificado==1) actualizar_pagina(posible_reemplazo);
                    free(posible_reemplazo->contenido);
                    free(posible_reemplazo);
                    CACHE->puntero++;
                    return;
                } else {
                    posible_reemplazo->bit_uso=0;
                    list_add_in_index(CACHE->entradas, CACHE->puntero, posible_reemplazo);
                }
                CACHE->puntero++;
                if(CACHE->puntero==ENTRADAS_CACHE){
                    CACHE->puntero = 0;
                }
            }
            }

        break;
        case CLOCKM:
            for(int32_t i=0; i<ENTRADAS_CACHE; i++){
                Entrada_cache_t* posible_reemplazo = list_get(CACHE->entradas, CACHE->puntero);
                if(posible_reemplazo->bit_uso==0 && posible_reemplazo->bit_modificado==0){
                    list_add_in_index(CACHE->entradas, CACHE->puntero, nuevo);
                    free(posible_reemplazo->contenido);
                    free(posible_reemplazo);
                    CACHE->puntero++;
                    return;
                }
                CACHE->puntero++;
                if(CACHE->puntero==ENTRADAS_CACHE){
                    CACHE->puntero = 0;
                }
            }
            for(int32_t j = 0; j<2; j++){
                for(int32_t i=0; i<ENTRADAS_CACHE; i++){
                Entrada_cache_t* posible_reemplazo = list_get(CACHE->entradas, CACHE->puntero);
                if(posible_reemplazo->bit_uso==0){
                    list_add_in_index(CACHE->entradas, CACHE->puntero, nuevo);
                    if(posible_reemplazo->bit_modificado==1) actualizar_pagina(posible_reemplazo);
                    free(posible_reemplazo->contenido);
                    free(posible_reemplazo);
                    CACHE->puntero++;
                    return;
                } else {
                    posible_reemplazo->bit_uso=0;
                    list_add_in_index(CACHE->entradas, CACHE->puntero, posible_reemplazo);
                }
                CACHE->puntero++;
                if(CACHE->puntero==ENTRADAS_CACHE){
                    CACHE->puntero = 0;
                }
            }
            }
        break;
    }
}

void actualizar_pagina(Entrada_cache_t* entrada){
    t_request_actualizar* pedido_act = malloc(sizeof(t_request_actualizar));
    pedido_act->dir_fisica= obtener_marco(entrada->pagina);
    pedido_act->pid= pedido_instruccion->pid;
    pedido_act->valor= entrada->contenido;

    enviar_request_actualizar(sock_mem, pedido_act);

    t_paquete* paquete = recibir_paquete(sock_mem);
    t_response_actualizar* respuesta = deserializar_response_actualizar(paquete->buffer);
    if(respuesta->exito){
        log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", pedido_instruccion->pid, entrada->pagina, pedido_act->dir_fisica);
    }
}

char* obtener_contenido_pagina(int32_t nro_pagina){
    int32_t dir_fisica = obtener_marco(nro_pagina);

    t_request_page* pedido_pag = malloc(sizeof(t_request_page));
    pedido_pag->dir_fisica = dir_fisica;
    pedido_pag->pid = pedido_instruccion->pid;

    enviar_request_page(sock_mem, pedido_pag);

    t_paquete* paquete = recibir_paquete(sock_mem);
    t_response_read* contenido_pag = deserializar_response_read(paquete->buffer);

    char* contenido = string_duplicate(contenido_pag->valor);
    destruir_paquete(paquete);
    free(pedido_pag);
    free(contenido_pag->valor);
    free(contenido_pag);

    return contenido;
}

int32_t obtener_marco(int32_t nro_pagina){
    int32_t frame;
    if(ENTRADAS_TLB>0){
        frame = consultar_tlb(nro_pagina);
        if(frame==-1){
            t_request_get_frame* pedir_frame = malloc(sizeof(t_request_get_frame));
            pedir_frame->pid = pedido_instruccion->pid;
            pedir_frame->cantidad_entradas = info_memoria->cant_niveles;
            pedir_frame->entrada_tabla = calcular_entradas_por_tabla(nro_pagina);
            enviar_request_get_frame(sock_mem, pedir_frame);
            t_paquete* paquete = recibir_paquete(sock_mem);
            t_response_get_frame* respues_frame = deserializar_response_get_frame(paquete->buffer);
            frame = respues_frame->nro_marco;
            log_info(logger,"PID: %d - OBTENER MARCO - Página: %d - Marco: %d",pedido_instruccion->pid,nro_pagina,frame);
            agregar_entrada_tlb(nro_pagina, respues_frame-> nro_marco);
            destruir_paquete(paquete);
            free(pedir_frame->entrada_tabla);
            free(pedir_frame);
            free(respues_frame);
        }
    } else {
            t_request_get_frame* pedir_frame = malloc(sizeof(t_request_get_frame));
            pedir_frame->pid = pedido_instruccion->pid;
            pedir_frame->cantidad_entradas = info_memoria->cant_niveles;
            pedir_frame->entrada_tabla = calcular_entradas_por_tabla(nro_pagina);
            enviar_request_get_frame(sock_mem, pedir_frame);
            t_paquete* paquete = recibir_paquete(sock_mem);
            t_response_get_frame* respues_frame = deserializar_response_get_frame(paquete->buffer);
            frame = respues_frame->nro_marco;
            log_info(logger,"PID: %d - OBTENER MARCO - Página: %d - Marco: %d",pedido_instruccion->pid,nro_pagina,respues_frame->nro_marco);
            destruir_paquete(paquete);
            free(pedir_frame->entrada_tabla);
            free(pedir_frame);
            free(respues_frame);
    }
    return frame;
}

void agregar_entrada_tlb(int32_t nro_pagina, int32_t nro_frame){
    Entrada_tlb_t* nuevo = malloc(sizeof(Entrada_tlb_t));
    nuevo->marco = nro_frame;
    nuevo->pagina = nro_pagina;
    nuevo->tiempo = TLB->tiempo_actual;
    TLB->tiempo_actual++;

    if(list_size(TLB->entradas)<ENTRADAS_TLB){
        list_add(TLB->entradas, nuevo);
    } else {
        reemplazar_entrada_tlb(nuevo);
    }
}

void reemplazar_entrada_tlb(Entrada_tlb_t* entrada){
    switch(modo_tlb){
        case FIFO:
        list_replace_and_destroy_element(TLB->entradas, TLB->reemplazar_fifo,entrada,free);
        TLB->reemplazar_fifo ++;
        if(TLB->reemplazar_fifo == ENTRADAS_TLB){
            TLB->reemplazar_fifo = 0;
        }
        break;
        case LRU:
        Entrada_tlb_t* reemplazar = list_get_minimum(TLB->entradas, comparar_tiempo);

        list_remove_element(TLB->entradas, reemplazar);
        free(reemplazar);
        list_add(TLB->entradas, entrada);
    }
}

void *comparar_tiempo(void *entrada1_void,void * entrada2_void){
    Entrada_tlb_t * entrada1 = (Entrada_tlb_t *)entrada1_void;
    Entrada_tlb_t * entrada2 = (Entrada_tlb_t *)entrada2_void;
    if( fmin(entrada1->tiempo,entrada2->tiempo) == entrada1->tiempo ){
        return entrada1_void;
    }
    else{
        return entrada2_void;
    }
}

int32_t consultar_tlb(int32_t nro_pagina){

    bool esta_la_pagina(void *entrada_void){
        Entrada_tlb_t* entrada = (Entrada_tlb_t*)entrada_void;
        return (entrada->pagina==nro_pagina);
    }
    Entrada_tlb_t* entrada = list_find(TLB->entradas, esta_la_pagina);

    if(entrada!=NULL){
        log_info(logger, "PID: %d- TLB HIT - Pagina: %d",pedido_instruccion->pid,nro_pagina);
        entrada->tiempo=TLB->tiempo_actual;
        TLB->tiempo_actual++;
        return entrada->marco;
    } else {
        log_info(logger, "PID: %d- TLB MISS - Pagina: %d",pedido_instruccion->pid,nro_pagina);
        return -1;
    }
}
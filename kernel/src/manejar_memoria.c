#include "manejar_memoria.h"

void enviar_dump_memory(int socket_memoria, int pid) {

    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = DUMP_MEMORY;

    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = sizeof(int);
    paquete->buffer->offset = 0;
    paquete->buffer->stream = malloc(sizeof(int));
    memcpy(paquete->buffer->stream, &pid, sizeof(int));

    enviar_paquete(paquete, socket_memoria);

    destruir_paquete(paquete);  
}

void manejar_dump_memory(Pcb* proceso) {
    log_info(logger, "Proceso PID %d solicitó DUMP_MEMORY", proceso->pid);

    pthread_mutex_lock(&pcb->mutex_estado);
    cambiar_estado(proceso, BLOCKED);
    pthread_mutex_unlock(&pcb->mutex_estado);

    enviar_dump_memory(socket_memoria, proceso->pid);
    log_debug(logger, "Enviado pedido de dump de PID %d a Memoria", proceso->pid);

    t_paquete* respuesta = recibir_paquete(socket_memoria);

    log_debug(logger, "Memoria respondió a DUMP_MEMORY PID %d con código %d", proceso->pid, respuesta->codigo_operacion);
    
    if (respuesta->codigo_operacion == FINALIZACION_OK) {
        log_info(logger, "DUMP_MEMORY finalizado correctamente para PID %d", proceso->pid);

        pthread_mutex_lock(&pcb->mutex_estado);
        cambiar_estado(proceso, READY);
        pthread_mutex_unlock(&pcb->mutex_estado);
        pasar_a_ready(proceso); 

    } else {
        log_error(logger, "DUMP_MEMORY falló para PID %d, proceso enviado a EXIT", proceso->pid);
        manejar_exit(proceso);
    }

    destruir_paquete(respuesta);
}

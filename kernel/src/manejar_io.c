#include "manejar_io.h"

void* recepcion_io(void*) {
    while (1) {
        Io* io = malloc(sizeof(Io));
        io->socket_io = esperar_cliente(server_io);
        recibir_handshake(io->socket_io);

        t_paquete* paquete = recibir_paquete(io->socket_io);
        char* nombre = deserializar_string(paquete->buffer);
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);

        io->cola_io = list_create();
        io->ocupada = false;

        
        pthread_mutex_init(&io->mutex_cola_io, NULL);

        pthread_create(&hilo_ejecucion_io, NULL, ejecucion_io, io);

        pthread_mutex_lock(&mutex_diccionario_io);
        dictionary_put(diccionario_io, nombre, io);
        pthread_mutex_unlock(&mutex_diccionario_io);
        log_debug(logger, "Dispositivo IO '%s' conectado y escuchando", nombre);

        sem_post(&hay_ios);
    }
}

void* ejecucion_io(void* arg) {
    Io* io = (Io*) arg;

    while (1) {
        sem_wait(&hay_pedidos_io);

        pthread_mutex_lock(&io->mutex_cola_io);  // Usá el mutex del dispositivo
        T_pedido_io* pedido = list_remove(io->cola_io, 0);
        pthread_mutex_unlock(&io->mutex_cola_io);

        Pcb* pcb = pedido->pcb;

        // Enviar a módulo IO
        send(io->socket_io, &pcb->pid, sizeof(int32_t), 0);
        send(io->socket_io, &pedido->tiempo_io, sizeof(int32_t), 0);

        int resultado;
        int recv_status = recv(io->socket_io, &resultado, sizeof(int32_t), 0);

        if (recv_status <= 0) {
            log_error(logger, "IO desconectada mientras procesaba PID %d", pcb->pid);
            enviar_exit(pcb);
            free(pedido);
            continue;
        }

        // Proceso terminó su IO
        if (pcb->fue_suspendido) {
            pthread_mutex_lock(&pcb->mutex_estado);
            cambiar_estado(pcb, SUSPENDED_READY);
            pthread_mutex_unlock(&pcb->mutex_estado);

            pthread_mutex_lock(&mutex_cola_suspended_ready);
            list_add(cola_suspended_ready, pcb);
            pthread_mutex_unlock(&mutex_cola_suspended_ready);

            log_info(logger, "PID %d terminó IO y va a SUSPENDED_READY", pcb->pid);
            sem_post(&hay_procesos_suspended_ready);  // Si usás semáforo
        } else {
            pthread_mutex_lock(&pcb->mutex_estado);
            cambiar_estado(pcb, READY);
            pthread_mutex_unlock(&pcb->mutex_estado);
            pasar_a_ready(pcb);  // Usa semáforo y mutex de READY
            log_info(logger, "PID %d terminó IO y va a READY", pcb->pid);
        }

        free(pedido);  // Liberamos estructura del pedido
    }

    return NULL;
}


void manejar_io(t_paquete* paquete) {
    T_pedido_io* pedido = deserializar_pedido_io(paquete);

    if (dictionary_has_key(diccionario_io, pedido->nombre_io)) {
        Io* io = dictionary_get(diccionario_io, pedido->nombre_io);

        list_add(io->cola_io, pedido);
        sem_post(&hay_pedidos_io);
    } else {
        log_error(logger, "Dispositivo IO '%s' no existe. Terminando proceso PID %d", pedido->nombre_io, pedido->pcb->pid);
        enviar_exit(pedido->pcb);
    }
}

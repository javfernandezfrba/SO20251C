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

        pthread_create(&hilo_ejecucion_io, NULL, ejecucion_io, io);

        pthread_mutex_lock(&mutex_diccionario_io);
        dictionary_put(diccionario_io, nombre, io);
        pthread_mutex_unlock(&mutex_diccionario_io);
        sem_post(&hay_ios);
    }
}

void* ejecucion_io(void* arg) {
    Io* io = (Io*) arg;
    while (1) {
        sem_wait(&hay_pedidos_io);
        pthread_mutex_lock(&mutex_cola_io);
        T_pedido_io* pedido = list_remove(io->cola_io, 0);
        pthread_mutex_unlock(&mutex_cola_io);

        send(io->socket_io, &pedido->pcb->pid, sizeof(int32_t), 0);
        send(io->socket_io, &pedido->tiempo_io, sizeof(int32_t), 0);

        int resultado;
        recv(io->socket_io, &resultado, sizeof(int32_t), 0);

        if(resultado == 1){
            if(pedido->pcb->estado == BLOCKED){
                pasar_a_ready(pedido->pcb);
            } else {
                pasar_a_susp_ready(pedido->pcb);
            }
        }

    }
}

void manejar_io(t_paquete* paquete) {
    T_pedido_io* pedido = deserializar_pedido_io(paquete);

    if (dictionary_has_key(diccionario_io, pedido->nombre_io)) {
        Io* io = dictionary_get(diccionario_io, pedido->nombre_io);

        list_add(io->cola_io, pedido);
        sem_post(&hay_pedidos_io);
    } else {
        enviar_exit(pedido->pcb);
    }
}

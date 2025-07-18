#include "pmp.h"

// manejar_bloque es la primera funcion que llamamos en la syscall de IO

void manejar_bloqueo(Pcb* pcb) {
    pthread_mutex_lock(&pcb->mutex_estado);
    cambiar_estado(pcb, BLOCKED);
    pthread_mutex_unlock(&pcb->mutex_estado);

    pthread_t hilo_timer;
    Pcb* copia_para_hilo = pcb;

    pthread_create(&hilo_timer, NULL, timer_bloqueo, (void*) copia_para_hilo);
    pthread_detach(hilo_timer);
}

// Es la funcion dentro del HILO

void* timer_bloqueo(void* arg) {
    Pcb* pcb = (Pcb*) arg;

    log_debug(logger, "Inicia temporizador de suspensión para PID %d", pcb->pid);
    usleep(TIEMPO_SUSPENSION * 1000);  // De ms a microsegundos (opcional)

    if (*pcb->estado == BLOCKED) {
        log_info(logger, "PID %d superó el tiempo en BLOCKED. Se suspende", pcb->pid);

        suspender_proceso(pcb);

    } else {
        log_info(logger, "PID %d se desbloqueó antes del timeout", pcb->pid);
    }

    return NULL;
}

//Funcion dentro de la funcion del HILO
void suspender_proceso(Pcb* pcb) {
    pthread_mutex_lock(&pcb->mutex_estado);
    cambiar_estado(pcb, SUSPENDED_BLOCKED);
    pthread_mutex_unlock(&pcb->mutex_estado);

    pcb->fue_suspendido = true;

    log_info(logger, "PID %d suspendido. Pidiendo el Swap a Memoria", pcb->pid);

    enviar_suspension_a_memoria(socket_memoria, pcb->pid); 

    intentar_admitir_procesos(); 
}

//Enviar suspension a memoria
void enviar_suspension_a_memoria(int socket, int pid) {
    
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = SUSPENDER_PROCESO;

    // Crea buffer con el PID
    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = sizeof(int);
    paquete->buffer->stream = malloc(sizeof(int));
    memcpy(paquete->buffer->stream, &pid, sizeof(int));

 
    enviar_paquete(paquete, socket);
    destruir_paquete(paquete);  // Liberar lo enviado

    // Espera respuesta de Memoria
    t_paquete* respuesta = recibir_paquete(socket);

    if (respuesta->codigo_operacion == SUSPENSION_OK) {
        log_info(logger, "Memoria confirmó suspensión de PID %d", pid);
    } else {
        log_error(logger, "Error al suspender PID %d. Código recibido: %d", pid, respuesta->codigo_operacion);
    }

    destruir_paquete(respuesta);
}



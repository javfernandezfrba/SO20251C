#include "plani_largo.h"

void* planificador_largo_plazo(void* arg) {
    sem_wait(&sem_plp);  // Espera inicial hasta que se presione Enter
    log_info(logger, " PLP iniciado");

    while (true) {
        sem_wait(&hay_espacio_memoria);
        sem_wait(&hay_procesos_new);  // Espera que haya al menos un proceso en NEW

        // Si hay procesos en SUSPENDED_READY, no seguimos con NEW
        if (!list_is_empty(cola_susp_ready)) {
            log_info(logger, "Hay procesos en SUSPENDED_READY, NEW en espera");
            sleep(1);
            sem_post(&hay_procesos_new);  // Devolvés el permiso para reintentar luego
            continue;
        }

        if (strcmp(algoritmo_cola_new, "FIFO") == 0) {
            pthread_mutex_lock(&mutex_cola_new);
            Pcb* proceso = list_remove(cola_new, 0);
            pthread_mutex_unlock(&mutex_cola_new);

            if (solicitar_espacio_memoria(proceso)) {
                log_info(logger, "(%d) - Cargado en memoria - Estado: READY", proceso->pid);
                pasar_a_ready(proceso);
                sem_post(&hay_espacio_memoria);
            } else {
                log_info(logger, "(%d) - Memoria llena, reintentando luego (FIFO)", proceso->pid);
                pthread_mutex_lock(&mutex_cola_new);
                list_add(cola_new, proceso);
                pthread_mutex_unlock(&mutex_cola_new);

                sleep(1);  // Para evitar busy waiting
                sem_post(&hay_procesos_new);  // Reintenta más adelante
            }

        } else if (strcmp(algoritmo_cola_new, "PMCP") == 0) {
            pthread_mutex_lock(&mutex_cola_new);
            list_sort(cola_new, comparar_por_tamanio);  // Orden ascendente por tamaño
            int i = 0;
            while (i < list_size(cola_new)) {
                Pcb* proceso = list_get(cola_new, i);

                if (solicitar_espacio_memoria(proceso)) {
                    proceso = list_remove(cola_new, i);
                    pthread_mutex_unlock(&mutex_cola_new);

                    log_info(logger, "(%d) - Cargado en memoria - Estado: READY", proceso->pid);
                    pasar_a_ready(proceso);
                    sem_post(&hay_espacio_memoria);
                    break;  // Termino el ciclo (solo muevo uno por iteración)

                } else {
                    i++;
                }
            }
            if (i == list_size(cola_new)) {
                pthread_mutex_unlock(&mutex_cola_new);
                log_info(logger, "No hay procesos que quepan en memoria (PMCP)");
                sleep(1);
                sem_post(&hay_procesos_new);  // Reintenta más adelante
            }
        } else {
            log_error(logger, "Algoritmo de ingreso a READY desconocido: %s", algoritmo_cola_new);
        }
    }

    return NULL;
}

// Funcion pasar a READY
void pasar_a_ready(Pcb* proceso) {
    pthread_mutex_lock(&pcb->mutex_estado);
    cambiar_estado(proceso, READY);
    pthread_mutex_unlock(&pcb->mutex_estado);
    pthread_mutex_lock(&mutex_cola_ready);
    list_add(cola_ready, proceso);
    pthread_mutex_unlock(&mutex_cola_ready);
    log_debug(logger, "Proceso PID %d encolado a READY", proceso->pid);
    sem_post(&hay_procesos_ready);
}

bool solicitar_espacio_memoria(Pcb* proceso) {
    int conexion = crear_conexion(ip_memoria, puerto_memoria);
    enviar_pcb_init(conexion, proceso->inicializador_pcb);
    return recibir_handshake(conexion);
}

void manejar_exit(Pcb* proceso) {
    log_info(logger, "Proceso PID %d finalizó. Notificando a Memoria...", proceso->pid);

    // 1. Enviar pedido a Memoria para liberar el proceso
    enviar_finalizar_a_memoria(socket_memoria, proceso->pid);

    // 2. Esperar confirmación de Memoria
    t_paquete* respuesta = recibir_paquete(socket_memoria);

    if (respuesta->codigo_operacion == FINALIZACION_OK) {
        log_info(logger, "Memoria liberó correctamente al proceso PID %d", proceso->pid);

        pthread_mutex_lock(&pcb->mutex_estado);
        cambiar_estado(proceso, EXIT); 
        pthread_mutex_unlock(&pcb->mutex_estado);

        loguear_metricas_exit(proceso);
       
        destruir_pcb(proceso);

        intentar_admitir_procesos();

        sem_post(&hay_espacio_memoria);

    } else {
        log_error(logger, "Error al finalizar proceso PID %d. Código recibido: %d",
                  proceso->pid, respuesta->codigo_operacion);
    }

    destruir_paquete(respuesta);
}

void enviar_finalizar_a_memoria(int socket, int pid) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = FINALIZAR_PROCESO;

    // Crea el buffer con solo el PID
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(int);
    buffer->offset = 0;
    buffer->stream = malloc(sizeof(int));
    memcpy(buffer->stream, &pid, sizeof(int));

    paquete->buffer = buffer;

    enviar_paquete(paquete, socket);

    destruir_paquete(paquete);  
}

void loguear_metricas_exit(Pcb* pcb) {
    log_info(logger,
        "## (%d) - Métricas de estado: NEW (%d) (%dms), READY (%d) (%dms), EXEC (%d) (%dms), BLOCKED (%d) (%dms), SUSPENDED_READY (%d) (%dms)",
        pcb->pid,

        pcb->contador_new,
        temporal_gettime(pcb->tiempo_new),

        pcb->contador_ready,
        temporal_gettime(pcb->tiempo_ready),

        pcb->contador_exec,
        temporal_gettime(pcb->tiempo_exec),

        pcb->contador_blocked,
        temporal_gettime(pcb->tiempo_blocked),

        pcb->contador_suspended_ready,
        temporal_gettime(pcb->tiempo_suspended_ready)
    );
}

void destruir_pcb(Pcb* pcb) {
    if (pcb == NULL) return;
    // Liberar el inicializador si existe
    if (pcb->inicializador_pcb) {
        free(pcb->inicializador_pcb->path);
        free(pcb->inicializador_pcb);
    }

    // Liberar todos los temporizadores de métricas si existen
    if (pcb->tiempo_new) temporal_destroy(pcb->tiempo_new);
    if (pcb->tiempo_ready) temporal_destroy(pcb->tiempo_ready);
    if (pcb->tiempo_exec) temporal_destroy(pcb->tiempo_exec);
    if (pcb->tiempo_blocked) temporal_destroy(pcb->tiempo_blocked);
    if (pcb->tiempo_suspended_ready) temporal_destroy(pcb->tiempo_suspended_ready);
    if (pcb->tiempo_inicio_estado) temporal_destroy(pcb->tiempo_inicio_estado);

    pthread_mutex_destroy(&pcb->mutex_estado);
 
    free(pcb);
}

void intentar_admitir_procesos() {
    log_info(logger, "Reintentando admisión tras liberación de Memoria");

    pthread_mutex_lock(&mutex_cola_susp_ready);

    if (!list_is_empty(cola_susp_ready)) {
        log_info(logger, "Cola SUSPENDED_READY con procesos pendientes");

        for (int i = 0; i < list_size(cola_susp_ready); i++) {
            Pcb* proceso = list_get(cola_susp_ready, i);

            if (solicitar_espacio_memoria(proceso)) {
                proceso = list_remove(cola_susp_ready, i);
                pthread_mutex_unlock(&mutex_cola_susp_ready);

                log_info(logger, "(%d) - Admitido desde SUSPENDED_READY → READY", proceso->pid);
                pasar_a_ready(proceso);
                return;  // solo admitimos uno por reintento
            }
        }

        pthread_mutex_unlock(&mutex_cola_susp_ready);
        log_info(logger, "Ningún proceso en SUSPENDED_READY pudo ser admitido");
        return;

    } else {
        pthread_mutex_unlock(&mutex_cola_susp_ready);
        log_info(logger, "SUSPENDED_READY vacía. Notificando al PLP para revisar NEW");
        sem_post(&hay_procesos_new);  // Deja que el PLP revise NEW
    }
}

void cambiar_estado(Pcb* pcb, T_estado nuevo_estado) {

    pthread_mutex_lock(&pcb->mutex_estado);

    // Calcular cuánto tiempo estuvo en el estado anterior
    uint32_t tiempo_en_estado = temporal_gettime(pcb->tiempo_inicio_estado);

    // Sumar tiempo al estado anterior
    switch (*pcb->estado) {
        case NEW:
            pcb->tiempo_new->tiempo += tiempo_en_estado;
            break;
        case READY:
            pcb->tiempo_ready->tiempo += tiempo_en_estado;
            break;
        case EXEC:
            pcb->tiempo_exec->tiempo += tiempo_en_estado;
            break;
        case BLOCKED:
            pcb->tiempo_blocked->tiempo += tiempo_en_estado;
            break;
        case SUSPENDED_READY:
            pcb->tiempo_suspended_ready->tiempo += tiempo_en_estado;
            break;
        default:
            break;
    }

    // Reiniciar el temporizador para el nuevo estado
    temporal_restart(pcb->tiempo_inicio_estado);

    // Actualizar el estado
    *pcb->estado = nuevo_estado;

    // Incrementar contador del nuevo estado
    switch (nuevo_estado) {
        case NEW:
            pcb->contador_new++;
            break;
        case READY:
            pcb->contador_ready++;
            break;
        case EXEC:
            pcb->contador_exec++;
            break;
        case BLOCKED:
            pcb->contador_blocked++;
            break;
        case SUSPENDED_READY:
            pcb->contador_suspended_ready++;
            break;
        default:
            break;
    }

    pthread_mutex_unlock(&pcb->mutex_estado);
}
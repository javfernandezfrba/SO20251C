#include <plani_medio.h>

void manejar_bloqueo(Pcb* pcb) {
    pthread_mutex_lock(&pcb->mutex_estado);
    cambiar_estado(pcb, BLOCKED);
    pthread_mutex_unlock(&pcb->mutex_estado);
    
    pthread_t hilo_timer;
    Pcb* copia_para_hilo = pcb;

    pthread_create(&hilo_timer, NULL, timer_bloqueo, (void*) copia_para_hilo);
    pthread_detach(hilo_timer);
}

void* timer_bloqueo(void* arg) {
    Pcb* pcb = (Pcb*) arg;

    usleep(TIEMPO_SUSPENSION * 1000);  // De ms a microsegundos (opcional)

    if (*pcb->estado == BLOCKED) {
        log_info(logger, "PID %d superó el tiempo en BLOCKED. Se suspende", pcb->pid);

        suspender_proceso(pcb);

    } else {
        log_info(logger, "PID %d se desbloqueó antes del timeout", pcb->pid);
    }

    return NULL;
}

void* planificador_susp_ready(void* arg) {

    while (true) {
        sem_wait(&hay_espacio_memoria);
        sem_wait(&hay_procesos_susp_ready);  // Espera que haya al menos un proceso en susp_ready

        if (strcmp(algoritmo_cola_new, "FIFO") == 0) {
            pthread_mutex_lock(&mutex_cola_susp_ready);
            Pcb* proceso = list_remove(cola_susp_ready, 0);
            pthread_mutex_unlock(&mutex_cola_susp_ready);

            if (solicitar_espacio_memoria(proceso)) {
                log_info(logger, "(%d) - Cargado en memoria - Estado: READY", proceso->pid);
                pasar_a_ready(proceso);
                sem_post(&hay_espacio_memoria);
            } else {
                log_info(logger, "(%d) - Memoria llena, reintentando luego (FIFO)", proceso->pid);
                pthread_mutex_lock(&mutex_cola_susp_ready);
                list_add(cola_susp_ready, proceso);
                pthread_mutex_unlock(&mutex_cola_susp_ready);

                sleep(1);  // Para evitar busy waiting
                sem_post(&hay_procesos_susp_ready);  // Reintenta más adelante
            }

        } else if (strcmp(algoritmo_cola_new, "PMCP") == 0) {
            pthread_mutex_lock(&mutex_cola_susp_ready);
            list_sort(cola_susp_ready, comparar_por_tamanio);  // Orden ascendente por tamaño
            int i = 0;
            while (i < list_size(cola_susp_ready)) {
                Pcb* proceso = list_get(cola_susp_ready, i);

                if (solicitar_espacio_memoria(proceso)) {
                    proceso = list_remove(cola_susp_ready, i);
                    pthread_mutex_unlock(&cola_susp_ready);

                    log_info(logger, "(%d) - Cargado en memoria - Estado: READY", proceso->pid);
                    pasar_a_ready(proceso);
                    sem_post(&hay_espacio_memoria);
                    break;  // Termino el ciclo (solo muevo uno por iteración)

                } else {
                    i++;
                }
            }
            if (i == list_size(cola_susp_ready)) {
                pthread_mutex_unlock(&mutex_cola_susp_ready);
                log_info(logger, "No hay procesos que quepan en memoria (PMCP)");
                sleep(1);
                sem_post(&hay_procesos_susp_ready);  // Reintenta más adelante
            }
        }
    }

}

void pasar_a_susp_ready(Pcb* proceso) {
    pthread_mutex_lock(&pcb->mutex_estado);
    cambiar_estado(proceso, SUSPENDED_READY)
    pthread_mutex_unlock(&pcb->mutex_estado);
    pthread_mutex_lock(&mutex_cola_susp_ready);
    list_add(cola_susp_ready, proceso);
    pthread_mutex_unlock(&mutex_cola_susp_ready);
    sem_post(&hay_procesos_susp_ready);
}

void suspender_proceso(Pcb* pcb){
    pthread_mutex_lock(&pcb->mutex_estado);
    cambiar_estado(pcb, SUSPENDED_BLOCKED);
    pthread_mutex_unlock(&pcb->mutex_estado);
    int conexion = crear_conexion(ip_memoria, puerto_memoria);
    enviar_pedido_suspencion(conexion, pcb);
}
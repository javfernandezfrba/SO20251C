#include "plani_largo.h"

void* planificador_largo_plazo(void*) {
    while (1) {
        sem_wait(&hay_procesos_new);

        pthread_mutex_lock(&mutex_cola_new);
        Pcb* proceso = list_remove(cola_new, 0);
        pthread_mutex_unlock(&mutex_cola_new);

        if (solicitar_espacio_memoria(proceso)) {
            if(tipo_plani_corto==SRT){
                //falso ready
                pthread_mutex_lock(&mutex_cola_preready);
                list_add(preready, proceso);
                sem_post(&hay_procesos_preready);
                pthread_mutex_lock(&mutex_cola_preaready);
            } else {
                pthread_mutex_lock(&mutex_cola_ready);
                list_add(cola_ready, proceso);
                sem_post(&hay_procesos_ready);
                pthread_mutex_unlock(&mutex_cola_ready);
            }
            
        } else {
            pthread_mutex_lock(&mutex_cola_new);
            list_add(cola_new, proceso);
            pthread_mutex_unlock(&mutex_cola_new);
        }
    }
}

bool solicitar_espacio_memoria(Pcb* proceso) {
    int conexion = crear_conexion(ip_memoria, puerto_memoria);
    enviar_pcb_init(conexion, proceso->inicializador_pcb);
    return recibir_handshake(conexion);
}

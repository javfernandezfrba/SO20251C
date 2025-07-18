#include "plani_corto.h"

void* planificador_corto_plazo(void*) {
    while (1) {
        switch(tipo_plani_corto){
        case FIFO:
            sem_wait(&hay_procesos_ready);
            sem_wait(&hay_cpus_disponibles);

            pthread_mutex_lock(&mutex_cola_ready);
            Pcb* pcb_exec = list_remove(cola_ready, 0);
            pthread_mutex_unlock(&mutex_cola_ready);

            pthread_mutex_lock(&pcb->mutex_estado);
            cambiar_estado(pcb_exec, EXEC);
            pthread_mutex_unlock(&pcb->mutex_estado);


            pthread_mutex_lock(&mutex_lista_cpu);
            Cpu* cpu = list_remove(cpu_list, 0);
            pthread_mutex_unlock(&mutex_lista_cpu);

            log_debug(logger, "Enviando PID %d a ejecución en CPU %d", pcb_exec->pid, cpu->cpu_id);
            enviar_pcb_exec(cpu, pcb_exec);
            pthread_create(&hilo_escucha_operacion, NULL, escucha_operacion, cpu);
            break;
        default:
            sem_wait(&hay_procesos_ready);
            sem_wait(&hay_cpus_disponibles);

            pthread_mutex_lock(&mutex_cola_ready);
            list_sort(cola_new, comparar_estimador);
            Pcb* pcb_exec = list_remove(cola_ready, 0);
            pthread_mutex_unlock(&mutex_cola_ready);

            pcb_exec->estimado_rafaga=estimacion(pcb_exec);

            pthread_mutex_lock(&pcb->mutex_estado);
            cambiar_estado(pcb_exec, EXEC);
            pthread_mutex_unlock(&pcb->mutex_estado);

            pthread_mutex_lock(&mutex_lista_cpu);
            Cpu* cpu = list_remove(cpu_list, 0);
            pthread_mutex_unlock(&mutex_lista_cpu);

            pthread_mutex_lock(&mutex_diccionario_cpu);
            dictionary_put(diccionario_cpu_exec, itoa(cpu->cpu_id), cpu);
            pthread_mutex_unlock(&mutex_diccionario_cpu);

            log_debug(logger, "Enviando PID %d a ejecución en CPU %d", pcb_exec->pid, cpu->cpu_id);
            enviar_pcb_exec(cpu, pcb_exec);
            pthread_create(&hilo_escucha_operacion, NULL, escucha_operacion, cpu);
        }

    }
}

void* planificador_preready(void*){
    while(1) {
        sem_wait(&hay_procesos_preready);

        pthread_mutex_lock(&mutex_cola_preready);
        Pcb* pcb_preready = list_remove(cola_preready, 0);
        pthread_mutex_unlock(&mutex_cola_preready);
    
        if(list_is_empty(cpu_list)&&(!list_is_empty(lista_exec))){

            pthread_mutex_lock(&mutex_lista_exec);
            //ordeno la lista dejando al que mas tiempo le falte al principio
            list_sort(lista_exec, comparar_tiempo_restante);
            Pcb* pcb_exec = list_remove(cola_ready, 0);
            pthread_mutex_unlock(&mutex_lista_exec);

            if(estimacion(pcb_preready)<tiempo_restante(pcb_exec)){
                //si la estimacion es menor al tiempo restante desalojo
                desalojar_pcb(pcb_preready, pcb_exec);
            } else {
                //envio a ready el proceso de preready
                pthread_mutex_lock(&mutex_cola_ready);
                list_add(cola_ready, pcb_preready);
                sem_post(&hay_procesos_ready);
                pthread_mutex_unlock(&mutex_cola_ready);
                //devuelvo el proceso que sacamos de la lista de ejecucion
                pthread_mutex_lock(&mutex_lista_exec);
                list_add(lista_exec, pcb_exec);
                pthread_mutex_unlock(&mutex_lista_exec);
            }
        } else {
            //envio a ready el proceso de preready
            pthread_mutex_lock(&mutex_cola_ready);
            list_add(cola_ready, pcb_preready);
            sem_post(&hay_procesos_ready);
            pthread_mutex_unlock(&mutex_cola_ready);
        }
    }
}

void desalojar_pcb(Pcb* pcb_nuevo, Pcb* pcb_desalojado){
    pthread_mutex_lock(&mutex_diccionario_cpu);
    Cpu* cpu = dictionary_get(diccionario_cpu_exec, itoa(pcb_desalojado->cpu_id));
    pthread_mutex_unlock(&mutex_diccionario_cpu); 

    enviar_pcb_desalojo(cpu->socket_interrupt, pcb_nuevo);

    pthread_mutex_lock(&mutex_lista_exec);
    list_add(lista_exec, pcb_nuevo);
    pthread_mutex_unlock(&mutex_lista_exec);

    pthread_mutex_lock(&mutex_cola_ready);
    list_add(cola_ready, pcb_desalojado);
    sem_post(&hay_procesos_ready);
    pthread_mutex_unlock(&mutex_cola_ready);

    pthread_mutex_lock(&mutex_diccionario_cpu);
    dictionary_put(diccionario_cpu_exec, itoa(cpu->cpu_id), cpu);
    pthread_mutex_unlock(&mutex_diccionario_cpu); 
}


bool comparar_tiempo_restante(void* a, void* b){
    Pcb* pcb_a = (Pcb*) a;
    Pcb* pcb_b = (Pcb*) b;
    return tiempo_restante(a) >= tiempo_restante(b);
}

int64_t tiempo_restante(Pcb* pcb){
    return (pcb->estimado_rafaga)-(temporal_gettime(pcb->tiempo_exec));
}

bool comparar_estimador(void* a, void* b){
    Pcb* pcb_a = (Pcb*) a;
    Pcb* pcb_b = (Pcb*) b;

    return estimacion(a) <= estimacion(b);
}

int64_t estimacion(Pcb* pcb){
    int64_t est;
    if(pcb->contador_exec==0){
        est = (1-alfa)*(pcb->estimado_rafaga);
    } else {
        est = alfa*(temporal_gettime(pcb->tiempo_exec))+(1-alfa)*(pcb->estimado_rafaga);
    }
    return est;
}
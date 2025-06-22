#include "manejar_cpu.h"

void* recepcion_cpu(void*) {
    while(true) {
        Cpu* cpu = malloc(sizeof(Cpu));
        cpu->socket_dispatch = esperar_cliente(server_cpu_dispatch);
        cpu->socket_interrupt = esperar_cliente(server_cpu_interrupt);

        recibir_handshake(cpu->socket_dispatch);
        recibir_handshake(cpu->socket_interrupt);

        pthread_mutex_lock(&mutex_lista_cpu);
        list_add(cpu_list, cpu);
        pthread_mutex_unlock(&mutex_lista_cpu);

        sem_post(&hay_cpus_disponibles);
    }
}

void* escucha_operacion(void* arg) {
    Cpu* cpu = (Cpu*) arg;
    while(1) {
        t_paquete* paquete = recibir_paquete(cpu->socket_dispatch);
        switch(paquete->codigo_operacion) {
            case IO: manejar_io(paquete); break;
            case INIT_PROC: manejar_init_proc(paquete); break;
            case DUMP_MEMORY: manejar_dump_memory(paquete); break;
            case EXIT_OP: manejar_exit(paquete); break;
        }
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
    }
}

void manejar_init_proc(t_paquete* paquete) {
    t_pcb_init* init = deserializar_pcb_init(paquete->buffer);
    Pcb* pcb = malloc(sizeof(Pcb));
    pcb->pid = generar_pid();
    pcb->tamanio = init->tamanio;
    pcb->estado = NEW;
    pcb->inicializador_pcb = init;

  // Inicializar contadores
    pcb->contador_new = 1;
    pcb->contador_ready = 0;
    pcb->contador_exec = 0;
    pcb->contador_blocked = 0;
    pcb->contador_suspended_ready = 0;

    // Inicializar temporizadores
    pcb->tiempo_new = temporal_create();
    pcb->tiempo_ready = temporal_create();
    pcb->tiempo_exec = temporal_create();
    pcb->tiempo_blocked = temporal_create();
    pcb->tiempo_suspended_ready = temporal_create();
    pcb->tiempo_inicio_estado = temporal_create();

    
    pthread_mutex_lock(&mutex_cola_new);
    list_add(cola_new, pcb);
    sem_post(&hay_procesos_new);
    pthread_mutex_unlock(&mutex_cola_new);

    log_info(logger, "Proceso creado con PID %d", pcb->pid);
}

void manejar_dump_memory(t_paquete* paquete) {
    // TODO: implementar
}

int generar_pid() {
    return contador_pid++;
}

